/** @file
  LiuqinDispcc.h - DISPLAY_CC register map for liuqin (SM8475 "cape").

  Everything here is transcribed from the vendor kernel
  (MiCode/Xiaomi_Kernel_OpenSource, branch liuqin-t-oss,
   drivers/clk/qcom/dispcc-waipio.c, compatible "qcom,cape-dispcc")
  and the generic alpha-PLL helper in drivers/clk/qcom/clk-alpha-pll.c
  (CLK_ALPHA_PLL_TYPE_LUCID_EVO).

  Register block: base 0x0AF00000, size 0x20000 (DT node clock-controller@af00000).

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef LIUQIN_DISPCC_H_
#define LIUQIN_DISPCC_H_

#define DISPCC_BASE                     0x0AF00000ULL
#define DISPCC_SIZE                     0x00020000ULL

//
// Alpha PLL (Lucid Evo). Registers are relative to the PLL base.
//
#define DISP_PLL0_OFFSET                0x0000
#define DISP_PLL1_OFFSET                0x1000

#define PLL_OFF_OPMODE                  0x04
#define PLL_OFF_STATUS                  0x0C
#define PLL_OFF_L_VAL                   0x10
#define PLL_OFF_ALPHA_VAL               0x14
#define PLL_OFF_USER_CTL                0x18
#define PLL_OFF_USER_CTL_U              0x1C
#define PLL_OFF_CONFIG_CTL              0x20
#define PLL_OFF_CONFIG_CTL_U            0x24
#define PLL_OFF_CONFIG_CTL_U1           0x28
#define PLL_OFF_TEST_CTL                0x2C

#define PLL_LOCK_DET                    BIT31
#define PLL_OPMODE_STANDBY              0x0
#define PLL_OPMODE_RUN                  0x1
#define PLL_OPMODE_STANDBY_MASK         0x3

//
// PLL configuration constants.
// bi_tcxo is 19.2 MHz. VCO for the display PLLs is in the Lucid Evo table; these values
// drive PLL0 to a legal display VCO so mdss_mdp/pclk/byte sources have a parent.
//
#define BI_TCXO_HZ                      19200000ULL
#define PLL_CONFIG_CTL_LUCID_EVO        0x3F
#define PLL_CONFIG_CTL_U_LUCID_EVO      0x00
#define PLL_CONFIG_CTL_U1_LUCID_EVO     0x00
#define PLL_USER_CTL_LUCID_EVO          0x00000001   // enable FSM mode
#define PLL_USER_CTL_U_LUCID_EVO        0x00000000
#define PLL_TEST_CTL_LUCID_EVO          0x00000000

//
// Root clock generators (RCG2). The CMD_RCGR register is the command base; the
// configuration registers follow it (see clk-rcg2.c: CMD, CFG, M, N, D).
//
#define RCG_CMD_OFFSET                  0x0
#define RCG_CFG_OFFSET                  0x4
#define RCG_M_OFFSET                    0x8
#define RCG_N_OFFSET                    0xC
#define RCG_D_OFFSET                    0x10

#define DISP_CC_MDSS_MDP_CLK_SRC        0x80EC
#define DISP_CC_MDSS_PCLK0_CLK_SRC      0x80BC
#define DISP_CC_MDSS_PCLK1_CLK_SRC      0x80D4
#define DISP_CC_MDSS_BYTE0_CLK_SRC      0x8134
#define DISP_CC_MDSS_BYTE1_CLK_SRC      0x8150
#define DISP_CC_MDSS_ESC0_CLK_SRC       0x816C
#define DISP_CC_MDSS_ESC1_CLK_SRC       0x8184
#define DISP_CC_MDSS_VSYNC_CLK_SRC      0x811C
#define DISP_CC_MDSS_ROT_CLK_SRC        0x8104
#define DISP_CC_MDSS_AHB_CLK_SRC        0x8324
#define DISP_CC_XO_CLK_SRC              0xE044
#define DISP_CC_SLEEP_CLK_SRC           0xE060

//
// Branch enable registers: write BIT(0) to enable, read BIT(31) for halt.
//
#define DISP_CC_MDSS_AHB_CLK            0x80A4
#define DISP_CC_MDSS_BYTE0_CLK          0x8028
#define DISP_CC_MDSS_BYTE0_INTF_CLK     0x802C
#define DISP_CC_MDSS_BYTE1_CLK          0x8030
#define DISP_CC_MDSS_BYTE1_INTF_CLK     0x8034
#define DISP_CC_MDSS_AHB1_CLK           0xA020

#define BRANCH_ENABLE                   BIT0
#define BRANCH_HALT                     BIT31

//
// Divider for the byte clocks (clk_regmap_div: reg 0x814C, shift 0, width 4).
//
#define DISP_CC_MDSS_BYTE0_DIV_CLK_SRC  0x814C
#define DISP_CC_MDSS_BYTE1_DIV_CLK_SRC  0x8168
#define DIV_SHIFT                       0
#define DIV_WIDTH                       4

#endif /* LIUQIN_DISPCC_H_ */
