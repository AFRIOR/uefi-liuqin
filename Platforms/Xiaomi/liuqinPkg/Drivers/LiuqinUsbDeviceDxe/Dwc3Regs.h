/** @file
  Dwc3Regs.h - Synopsys DWC3 (device mode) register offsets used by the liuqin USB
  function driver.

  Layout follows the public Linux dwc3 driver (drivers/usb/dwc3/core.h); only the
  registers this driver touches are listed.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef LIUQIN_DWC3_REGS_H_
#define LIUQIN_DWC3_REGS_H_

//
// Global registers
//
#define DWC3_GCTL                   0xC110
#define DWC3_GCTL_CORESOFTRESET     BIT11
#define DWC3_GCTL_SCALEDOWN(n)      ((n) << 4)
#define DWC3_GCTL_DISSCRAMBLE       BIT3
#define DWC3_GCTL_DSBLCLKGTNG       BIT0

#define DWC3_GSTS                   0xC118
#define DWC3_GSTS_CSR_TIMEOUT       BIT4
#define DWC3_GSTS_CURMOD(n)         (((n) >> 0) & 0x3)
#define DWC3_GSTS_CURMOD_DEVICE     0x2

#define DWC3_GSNPSID                0xC120
#define DWC3_GSNPSID_MASK           0xffff0000

#define DWC3_GUSB2PHYCFG(n)         (0xC200 + ((n) * 4))
#define DWC3_GUSB2PHYCFG_PHYSOFTRST BIT31
#define DWC3_GUSB2PHYCFG_SUSPHY     BIT6
#define DWC3_GUSB2PHYCFG_ULPI_UTMI  BIT4
#define DWC3_GUSB2PHYCFG_PHYIF(n)   ((n) << 3)
#define DWC3_GUSB2PHYCFG_ENBLSLPM   BIT8

#define DWC3_GUSB3PIPECTL(n)        (0xC2C0 + ((n) * 4))
#define DWC3_GUSB3PIPECTL_PHYSOFTRST BIT31
#define DWC3_GUSB3PIPECTL_SUSPHY    BIT17

#define DWC3_GTXFIFOSIZ(n)          (0xC300 + ((n) * 4))
#define DWC3_GRXFIFOSIZ(n)          (0xC380 + ((n) * 4))

#define DWC3_GEVNTADRLO(n)          (0xC400 + ((n) * 0x10))
#define DWC3_GEVNTADRHI(n)          (0xC404 + ((n) * 0x10))
#define DWC3_GEVNTSIZ(n)            (0xC408 + ((n) * 0x10))
#define DWC3_GEVNTSIZ_INTMASK       BIT31
#define DWC3_GEVNTCOUNT(n)          (0xC40C + ((n) * 0x10))
#define DWC3_GEVNTCOUNT_MASK        0xFFFC

#define DWC3_GHWPARAMS0             0xC140
#define DWC3_GHWPARAMS1             0xC144
#define DWC3_GHWPARAMS3             0xC148
#define DWC3_GHWPARAMS6             0xC150

//
// Device-mode registers
//
#define DWC3_DCFG                   0xC700
#define DWC3_DCFG_DEVADDR_MASK      0x7F
#define DWC3_DCFG_DEVADDR(n)        ((n) & 0x7F)
#define DWC3_DCFG_SPEED_MASK        (0x7 << 1)
#define DWC3_DCFG_SUPERSPEED        (4 << 1)
#define DWC3_DCFG_HIGHSPEED         (0 << 1)
#define DWC3_DCFG_NUMP_MASK         (0x1F << 17)
#define DWC3_DCFG_LPM_CAP           BIT22

#define DWC3_DCTL                   0xC704
#define DWC3_DCTL_RUN_STOP          BIT31
#define DWC3_DCTL_CSFTRST           BIT30
#define DWC3_DCTL_L1HIBERNATION_EN  BIT17
#define DWC3_DCTL_KEEP_CONNECT      BIT19
#define DWC3_DCTL_IGNORE_CRC_ERR    BIT26
#define DWC3_DCTL_TSTCTRL_MASK      (0xF << 1)

#define DWC3_DEVTEN                 0xC708
#define DWC3_DEVTEN_DISCONNEVTEN    BIT0
#define DWC3_DEVTEN_CONNECTDONEEN   BIT2
#define DWC3_DEVTEN_USBRESETEN      BIT3
#define DWC3_DEVTEN_SETUPEN         BIT4
#define DWC3_DEVTEN_LINKSTATEN      BIT6
#define DWC3_DEVTEN_ERRTICERREN     BIT9

#define DWC3_DSTS                   0xC70C
#define DWC3_DSTS_CONNECTSPD_MASK   (0x7 << 0)
#define DWC3_DSTS_SUPERSPEED        (4 << 0)
#define DWC3_DSTS_HIGHSPEED         (0 << 0)
#define DWC3_DSTS_DEVCTRLHLT        BIT22

#define DWC3_DALEPENA               0xC720

#define DWC3_DEPCMDPAR2(n)          (0xC800 + ((n) * 0x10))
#define DWC3_DEPCMDPAR1(n)          (0xC804 + ((n) * 0x10))
#define DWC3_DEPCMDPAR0(n)          (0xC808 + ((n) * 0x10))
#define DWC3_DEPCMD(n)              (0xC80C + ((n) * 0x10))

#define DWC3_DEPCMD_CMDACT         BIT10
#define DWC3_DEPCMD_CMDIOC         BIT8

#define DWC3_DEPCMD_SETEPCONFIG     0x1
#define DWC3_DEPCMD_SETTRANSFRESOURCE 0x2
#define DWC3_DEPCMD_SETEPTRANSFER   0x3
#define DWC3_DEPCMD_STARTTRANSFER   0x6
#define DWC3_DEPCMD_CLEARSTALL      0x8
#define DWC3_DEPCMD_GETEPSTATE      0x10

#define DWC3_DEPXFERCFG_XFRLEN_MASK 0x7FFFF
#define DWC3_DEPXFERCFG_NUMP(n)     (((n) - 1) << 17)
#define DWC3_DEPXFERCFG_XFRLEN(n)   ((n) & 0x7FFFF)

//
// SETEPCONFIG parameters.
// param1 (DEPCMDPAR1): endpoint type, max packet size, FIFO number.
// param0 (DEPCMDPAR0): event enables, endpoint number, action.
// These bit positions follow the DWC3 databook / Linux core.h; they are marked for
// verification on the first on-device run.
//
#define DWC3_DEPCFG_EP_TYPE(n)          ((n) << 1)
#define DWC3_DEPCFG_MAX_PACKET_SIZE(n)  ((n) << 3)
#define DWC3_DEPCFG_FIFO_NUMBER(n)      ((n) << 17)

#define DWC3_DEPCFG_XFER_COMPLETE_EN    BIT8
#define DWC3_DEPCFG_XFER_IN_PROGRESS_EN BIT9
#define DWC3_DEPCFG_XFER_NOT_READY_EN   BIT10
#define DWC3_DEPCFG_EP_NUMBER(n)        ((n) << 25)
#define DWC3_DEPCFG_ACTION_INIT         0

#define DWC3_EP_TYPE_CONTROL            0
#define DWC3_EP_TYPE_ISOC               1
#define DWC3_EP_TYPE_BULK               2
#define DWC3_EP_TYPE_INTR               3

//
// Event buffer
//
#define DWC3_EVENT_BUFFER_SIZE      0x1000
#define DWC3_EVENT_TYPE_MASK        0x3F
#define DWC3_EVENT_TYPE_DEVT        0x01
#define DWC3_EVENT_TYPE_EP          0x02

#define DWC3_EVENT_DEVT_DISCONNECT  0x00
#define DWC3_EVENT_DEVT_CONNDONE    0x01
#define DWC3_EVENT_DEVT_RESET       0x06
#define DWC3_EVENT_DEVT_SETUP       0x08

typedef struct {
  UINT32  Count;
  UINT32  Param;
  UINT32  Status;
  UINT32  Type;
} DWC3_EVENT;

#endif /* LIUQIN_DWC3_REGS_H_ */
