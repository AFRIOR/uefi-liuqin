/** @file
  LiuqinIntfProbeDxe.c - read-only probe of the liuqin DPU INTF_1 tear block.

  Goal: confirm on real hardware what INTF_1+0x280..0x2b4 contains before writing the
  autorefresh register. The thor project (same SM8475 family) reports
  INTF_TEAR_AUTOREFRESH_CONFIG = 0x2b4 holding 0x8000003c (refresh every 60th TE ~ 1 Hz)
  and a fix to 0x80000001 (every TE ~ 60 Hz). liuqin's DPU is at a different base and its
  vendor kernel ships an older dpu_hw_intf.c without the TEAR defines, so the offset has to
  be verified before it is written.

  INTF_1 base comes from the device tree, qcom,mdss_dsi_ctrl0 reg-names "mdp_intf_base"
  = 0xAE36000.

  This driver writes nothing to the DPU. It only reads and paints.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/UefiBootServicesTableLib.h>

#define FB_BASE        0xB8000000ULL
#define FB_WIDTH       1800
#define INTF1_BASE     0x0AE36000ULL

//
// The tear block as reported for the SM8450 family (newer dpu_hw_intf.c):
//   INTF_TEAR_INT_CONFIG        0x280
//   INTF_TEAR_INT_STATUS        0x284
//   INTF_TEAR_INT_CLEAR         0x288
//   INTF_TEAR_LINE_COUNT        0x2A0
//   INTF_TEAR_AUTOREFRESH_CONFIG 0x2B4
//
#define TEAR_INT_CONFIG      0x280
#define TEAR_INT_STATUS      0x284
#define TEAR_LINE_COUNT      0x2A0
#define TEAR_AUTOREFRESH     0x2B4
#define INTF_FRAME_COUNT     0x0AC

STATIC CONST UINT8  mHexFont[16][7] = {
  { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E }, { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E },
  { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F }, { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E },
  { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 }, { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E },
  { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E }, { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 },
  { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E }, { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C },
  { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 }, { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E },
  { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E }, { 0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C },
  { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F }, { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 },
};

STATIC
VOID
PaintHex (
  IN UINTN   Row,
  IN UINT32  Color,
  IN UINT64  Value,
  IN UINTN   Digits
  )
{
  volatile UINT32  *Fb;
  UINTN            X;
  UINTN            Y;
  UINTN            D;
  UINTN            Col;
  UINTN            G;
  UINT8            Bits;

  Fb = (volatile UINT32 *)(UINTN)FB_BASE;
  X  = 40;

  for (Y = Row; Y < Row + 46; Y++) {
    for (Col = X; Col < X + (Digits * 36) + 30; Col++) {
      Fb[(Y * FB_WIDTH) + Col] = 0xFF101010;
    }
  }

  for (D = 0; D < Digits; D++) {
    G = (UINTN)((Value >> (4 * ((Digits - 1) - D))) & 0xF);
    for (Y = 0; Y < 7; Y++) {
      Bits = mHexFont[G][Y];
      for (Col = 0; Col < 5; Col++) {
        if ((Bits >> (4 - Col)) & 1) {
          for (UINTN Sy = 0; Sy < 6; Sy++) {
            for (UINTN Sx = 0; Sx < 6; Sx++) {
              Fb[(((Row + (Y * 6)) + Sy) * FB_WIDTH) + X + (Col * 6) + Sx] = Color;
            }
          }
        }
      }
    }
    X += 36;
  }
}

/**
  Read a 32-bit DPU register without aborting the firmware on a bad address.

  There is no exception handler in this loader, so a wrong offset would hang the board.
  The address is therefore range-checked against the INTF_1 window first.
**/
STATIC
BOOLEAN
SafeRead (
  IN  UINTN   Offset,
  OUT UINT32  *Value
  )
{
  UINTN  Addr = (UINTN)(INTF1_BASE + Offset);

  // INTF blocks are 0x1000 apart; stay inside the INTF_1 window.
  if (Offset >= 0x1000) {
    return FALSE;
  }
  *Value = MmioRead32 (Addr);
  return TRUE;
}

EFI_STATUS
EFIAPI
LiuqinIntfProbeEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  UINT32   V280, V284, V2A0, V2B4, V0AC;
  UINT32   Frame1, Frame2;

  V0AC = 0;
  V280 = 0;
  V284 = 0;
  V2A0 = 0;
  V2B4 = 0;

  // Keep every read result visible even if one of them is not painted below.
  if (!SafeRead (INTF_FRAME_COUNT, &V0AC) ||
      !SafeRead (TEAR_INT_CONFIG,  &V280) ||
      !SafeRead (TEAR_INT_STATUS,  &V284) ||
      !SafeRead (TEAR_LINE_COUNT,  &V2A0) ||
      !SafeRead (TEAR_AUTOREFRESH, &V2B4))
  {
    DEBUG ((DEBUG_ERROR, "LiuqinIntfProbe: an offset left the INTF_1 window\n"));
  }

  //
  // Two frame-count samples: if the panel refreshes at ~1 Hz they will usually be equal,
  // which is the symptom the thor project describes.
  //
  Frame1 = MmioRead32 ((UINTN)(INTF1_BASE + INTF_FRAME_COUNT));
  for (UINTN I = 0; I < 200; I++) {
    gBS->Stall (1000);   // ~200 ms
  }
  Frame2 = MmioRead32 ((UINTN)(INTF1_BASE + INTF_FRAME_COUNT));

  // Row layout: label colour = readable/not, value in white.
  PaintHex (2400, 0xFF00FFFF, V2B4, 8);   // autorefresh config
  PaintHex (2470, 0xFFFFFFFF, V280, 8);   // tear int config
  PaintHex (2540, 0xFFFFFFFF, V2A0, 8);   // tear line count
  PaintHex (2610, 0xFFFFFFFF, V0AC, 8);   // frame count (t0)
  PaintHex (2680, 0xFF00FF00, ((UINT64)Frame2 - Frame1) & 0xFFFF, 4);  // frames in 200 ms

  DEBUG ((
    DEBUG_ERROR,
    "LiuqinIntfProbe: INTF1=0x%lx autorefresh=0x%x tearint=0x%x tearline=0x%x status=0x%x "
    "frame=%u->%u (%u frames/200ms)\n",
    (UINT64)INTF1_BASE,
    V2B4, V280, V2A0, V284, Frame1, Frame2, Frame2 - Frame1
    ));

  return EFI_SUCCESS;
}
