/** @file
  LiuqinDispccDxe.c - bring up the liuqin display clock controller from UEFI.

  The vendor DisplayDxe cannot be used on a freshly built firmware volume: its XBL handoff
  needs the stock firmware's own code at the FD window. So the display clocks are programmed
  directly here, the same way the USB driver handles GCC.

  What this driver does:
    1. Publish bands that show how far it got (the panel is the only output).
    2. Lock DISP_CC_PLL0 (Lucid Evo, parent bi_tcxo 19.2 MHz).
    3. Program and enable the MDSS root clock generators.
    4. Un-halt the AHB / byte / MDP branches.

  What it does NOT do (next step): the DSI controller, DSI PHY and panel init sequence. Those
  live in the vendor media tree which Xiaomi did not publish, so they have to be written from
  the panel's datasheet or captured from a running Android.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/UefiBootServicesTableLib.h>

#include "LiuqinDispcc.h"

#define FB_BASE     0xB8000000ULL
#define FB_WIDTH    1800
#define BAND_ROW    2050     // below the SEC markers, above the DXE probe rows

STATIC
VOID
Band (
  IN UINTN   Index,
  IN UINT32  Color
  )
{
  volatile UINT32  *Fb;
  UINTN            X;
  UINTN            Y;

  Fb = (volatile UINT32 *)(UINTN)FB_BASE;
  for (Y = BAND_ROW + (Index * 20); Y < BAND_ROW + (Index * 20) + 16; Y++) {
    for (X = 0; X < FB_WIDTH; X++) {
      Fb[(Y * FB_WIDTH) + X] = Color;
    }
  }
}

STATIC
UINT32
DispccRead (
  IN UINTN  Offset
  )
{
  return MmioRead32 ((UINTN)DISPCC_BASE + Offset);
}

STATIC
VOID
DispccWrite (
  IN UINTN   Offset,
  IN UINT32  Value
  )
{
  MmioWrite32 ((UINTN)DISPCC_BASE + Offset, Value);
}

/**
  Wait for a branch to stop reporting halt.
**/
STATIC
BOOLEAN
BranchEnable (
  IN UINTN  Offset
  )
{
  UINTN  Spent;

  DispccWrite (Offset, DispccRead (Offset) | BRANCH_ENABLE);
  for (Spent = 0; Spent < 10000; Spent += 10) {
    if ((DispccRead (Offset) & BRANCH_HALT) == 0) {
      return TRUE;
    }
    gBS->Stall (10);
  }
  return FALSE;
}

/**
  Lock one Lucid Evo alpha PLL sitting at PllOffset inside DISPCC.

  The sequence follows clk_lucid_evo_pll_configure() + alpha_pll_lucid_evo_enable():
  program L/alpha/config, put the PLL in RUN, then wait for LOCK_DET.
**/
STATIC
BOOLEAN
PllLock (
  IN UINTN   PllOffset,
  IN UINT32  LVal,
  IN UINT32  AlphaVal
  )
{
  UINTN  Spent;
  UINTN  Base;

  Base = PllOffset;

  // Divide-by-1 on the output, FSM enabled, no post-divider tricks.
  DispccWrite (Base + PLL_OFF_USER_CTL,   PLL_USER_CTL_LUCID_EVO);
  DispccWrite (Base + PLL_OFF_USER_CTL_U, PLL_USER_CTL_U_LUCID_EVO);

  DispccWrite (Base + PLL_OFF_CONFIG_CTL,   PLL_CONFIG_CTL_LUCID_EVO);
  DispccWrite (Base + PLL_OFF_CONFIG_CTL_U, PLL_CONFIG_CTL_U_LUCID_EVO);
  DispccWrite (Base + PLL_OFF_CONFIG_CTL_U1, PLL_CONFIG_CTL_U1_LUCID_EVO);
  DispccWrite (Base + PLL_OFF_TEST_CTL,     PLL_TEST_CTL_LUCID_EVO);

  DispccWrite (Base + PLL_OFF_L_VAL,     LVal);
  DispccWrite (Base + PLL_OFF_ALPHA_VAL, AlphaVal);

  // Run the PLL.
  DispccWrite (Base + PLL_OFF_OPMODE, PLL_OPMODE_RUN);

  for (Spent = 0; Spent < 200000; Spent += 100) {
    if ((DispccRead (Base + PLL_OFF_STATUS) & PLL_LOCK_DET) != 0) {
      return TRUE;
    }
    gBS->Stall (100);
  }
  return FALSE;
}

/**
  Program a root clock generator to run from its default parent at the requested divider.

  Only the CFG register is touched: the vendor tables pick a specific parent + M/N/D; here the
  goal is a legal, running clock so the DSI/PHY blocks have a source. The exact rates get
  fixed when the panel timings are known.
**/
STATIC
VOID
RcgProgram (
  IN UINTN   CmdRcgr,
  IN UINT32  Divider
  )
{
  UINT32  Reg;

  // CFG: src_sel = 0, div = Divider (bits 0..7), no m/n/d predivider.
  Reg = DispccRead (CmdRcgr + RCG_CFG_OFFSET);
  Reg &= ~0xFFu;
  Reg |= (Divider & 0xFFu);
  DispccWrite (CmdRcgr + RCG_CFG_OFFSET, Reg);

  // M/N/D = 0 keeps the RCG in "D=0 => bypass divider" mode, a safe default.
  DispccWrite (CmdRcgr + RCG_M_OFFSET, 0);
  DispccWrite (CmdRcgr + RCG_N_OFFSET, 0);
  DispccWrite (CmdRcgr + RCG_D_OFFSET, 0);

  // Update the configuration: set the root-enable bit of CMD_RCGR.
  DispccWrite (CmdRcgr + RCG_CMD_OFFSET, BIT0);
  gBS->Stall (100);
}

EFI_STATUS
EFIAPI
LiuqinDispccEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  BOOLEAN  Pll0Ok;
  BOOLEAN  AhbOk;
  BOOLEAN  Byte0Ok;

  Band (0, 0xFFFF00FF);   // magenta: driver entered

  //
  // PLL0: bi_tcxo 19.2 MHz. L = 0x1C (28) gives 537.6 MHz, a legal Lucid Evo VCO for the
  // display subsystem; alpha 0 keeps it integral while the panel timings are unknown.
  //
  Pll0Ok = PllLock (DISP_PLL0_OFFSET, 0x1C, 0x00);
  Band (1, Pll0Ok ? 0xFF00FF00 : 0xFFFF0000);   // green locked / red failed

  //
  // Root generators. Divider 1 for now; the DSI byte/pixel rates are set once the panel
  // timing is known. Programming them here proves the RCG path works.
  //
  RcgProgram (DISP_CC_MDSS_AHB_CLK_SRC,  1);
  RcgProgram (DISP_CC_MDSS_MDP_CLK_SRC,  1);
  RcgProgram (DISP_CC_MDSS_PCLK0_CLK_SRC, 1);
  RcgProgram (DISP_CC_MDSS_BYTE0_CLK_SRC, 1);
  RcgProgram (DISP_CC_MDSS_ESC0_CLK_SRC, 1);
  RcgProgram (DISP_CC_XO_CLK_SRC,        1);

  //
  // Byte clock divider (clk_regmap_div at 0x814C, shift 0 width 4): 1.
  //
  DispccWrite (DISP_CC_MDSS_BYTE0_DIV_CLK_SRC, 1);

  //
  // Un-halt the branches the display pipeline needs first.
  //
  AhbOk   = BranchEnable (DISP_CC_MDSS_AHB_CLK);
  Byte0Ok = BranchEnable (DISP_CC_MDSS_BYTE0_CLK);
  BranchEnable (DISP_CC_MDSS_BYTE0_INTF_CLK);

  Band (2, AhbOk   ? 0xFF00FF00 : 0xFFFF0000);
  Band (3, Byte0Ok ? 0xFF00FF00 : 0xFFFF0000);

  DEBUG ((
    DEBUG_WARN,
    "LiuqinDispcc: pll0=%d ahb=%d byte0=%d\n",
    Pll0Ok, AhbOk, Byte0Ok
    ));

  return EFI_SUCCESS;
}
