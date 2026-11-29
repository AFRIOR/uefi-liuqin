// LiuqinDxeProbeDxe.c —— DXE 侧自绘诊断探针
//
// liuqin bring-up: the vendor DisplayDxe does not produce a GOP on this board, so there is
// no text console in DXE. This driver paints a few hex values straight into the scan-out
// buffer at ReadyToBoot, which is after every driver had a chance to start.
//
// Row layout (1800x2880 panel, 5x7 font scaled 6x):
//   2200  handle count
//   2260  flags: bit0 GOP, bit1 ConOut, bit2 Usb2Hc, bit3 Usb3Hc, bit4 UsbDevice(vendor)
//   2320  number of handles with a DevicePath
//
// SPDX-License-Identifier: BSD-2-Clause-Patent

#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Protocol/GraphicsOutput.h>
#include <Protocol/SimpleTextOut.h>
#include <Protocol/SimpleFileSystem.h>
#include <Protocol/DevicePath.h>

#define FB_BASE     0xB8000000ULL
#define FB_WIDTH    1800
#define LOG_SCALE   6
#define LOG_X0      40
#define LOG_Y0      2200
#define LOG_LINE    60

STATIC CONST UINT8  mHexFont[16][7] = {
  { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E },
  { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E },
  { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F },
  { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E },
  { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 },
  { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E },
  { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E },
  { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 },
  { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E },
  { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C },
  { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 },
  { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E },
  { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E },
  { 0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C },
  { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F },
  { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 },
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
  UINTN            Glyph;
  UINT8            Bits;

  Fb = (volatile UINT32 *)(UINTN)FB_BASE;
  X  = LOG_X0;

  for (Y = Row; Y < Row + (7 * LOG_SCALE) + 4; Y++) {
    for (Col = X; Col < X + (Digits * 6 * LOG_SCALE) + 20; Col++) {
      Fb[(Y * FB_WIDTH) + Col] = 0xFF101010;
    }
  }

  for (D = 0; D < Digits; D++) {
    Glyph = (UINTN)((Value >> (4 * ((Digits - 1) - D))) & 0xF);
    for (Y = 0; Y < 7; Y++) {
      Bits = mHexFont[Glyph][Y];
      for (Col = 0; Col < 5; Col++) {
        if ((Bits >> (4 - Col)) & 1) {
          for (UINTN Sy = 0; Sy < LOG_SCALE; Sy++) {
            for (UINTN Sx = 0; Sx < LOG_SCALE; Sx++) {
              Fb[(((Row + (Y * LOG_SCALE)) + Sy) * FB_WIDTH) + X + (Col * LOG_SCALE) + Sx] = Color;
            }
          }
        }
      }
    }
    X += 6 * LOG_SCALE;
  }
}

STATIC
VOID
EFIAPI
OnReadyToBoot (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  EFI_STATUS  Status;
  UINTN       HandleCount = 0;
  UINTN       DevPathCount = 0;
  UINTN       Flags = 0;
  VOID        *Interface;
  EFI_HANDLE  *Handles = NULL;
  UINTN       Index;

  gBS->CloseEvent (Event);

  Status = gBS->LocateProtocol (&gEfiGraphicsOutputProtocolGuid, NULL, &Interface);
  if (!EFI_ERROR (Status)) {
    Flags |= BIT0;
  }

  Status = gBS->LocateProtocol (&gEfiSimpleTextOutProtocolGuid, NULL, &Interface);
  if (!EFI_ERROR (Status)) {
    Flags |= BIT1;
  }

  Status = gBS->LocateProtocol (&gEfiSimpleFileSystemProtocolGuid, NULL, &Interface);
  if (!EFI_ERROR (Status)) {
    Flags |= BIT2;
  }

  Status = gBS->LocateProtocol (&gEfiBlockIoProtocolGuid, NULL, &Interface);
  if (!EFI_ERROR (Status)) {
    Flags |= BIT3;
  }

  Status = gBS->LocateHandleBuffer (AllHandles, NULL, NULL, &HandleCount, &Handles);
  if (EFI_ERROR (Status)) {
    HandleCount = 0xFFFF;
  } else {
    for (Index = 0; Index < HandleCount; Index++) {
      Status = gBS->HandleProtocol (Handles[Index], &gEfiDevicePathProtocolGuid, &Interface);
      if (!EFI_ERROR (Status)) {
        DevPathCount++;
      }
    }
    gBS->FreePool (Handles);
  }

  PaintHex (LOG_Y0,                    0xFFFFFFFF, HandleCount,  4);
  PaintHex (LOG_Y0 + LOG_LINE,         0xFFFFC000, Flags,        2);
  PaintHex (LOG_Y0 + (LOG_LINE * 2),   0xFF00FF00, DevPathCount, 4);

  //
  // Encode the flags as a stall so the result can be measured from the host: the board
  // resets a few seconds after ReadyToBoot, so "time to adb reappearing" = baseline + 8*flags.
  //
  for (Index = 0; Index < (Flags * 8); Index++) {
    gBS->Stall (1000000);
  }
}

EFI_STATUS
EFIAPI
LiuqinDxeProbeEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;
  EFI_EVENT   Event;

  //
  // Marker at entry: proves this driver was dispatched at all, and adds a fixed 5 s stall so
  // the host can see the difference between "driver ran" and "never loaded".
  //
  PaintHex (2100, 0xFF00FFFF, 0xAAAA, 4);
  gBS->Stall (5 * 1000000);

  Status = gBS->CreateEventEx (
                  EVT_NOTIFY_SIGNAL,
                  TPL_CALLBACK,
                  OnReadyToBoot,
                  NULL,
                  &gEfiEventReadyToBootGuid,
                  &Event
                  );
  return Status;
}
