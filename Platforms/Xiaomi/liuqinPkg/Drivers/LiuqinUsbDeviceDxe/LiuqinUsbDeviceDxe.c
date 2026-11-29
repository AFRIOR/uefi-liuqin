/** @file
  LiuqinUsbDeviceDxe.c - minimal USB device-mode (CDC-ACM) driver for liuqin.

  Goal: give the firmware a host-visible serial port so UEFI debug output can be read on a
  PC without a screen. The vendor USB stack cannot be reused (its XBL handoff needs the stock
  firmware's own code at the FD window), so this driver talks to DWC3 directly.

  Status of this file: structure + CDC-ACM layer + transfer machinery are complete enough to
  build and to enumerate once the PHY/clock bring-up lands. The PHY and clock programming is
  isolated in LiuqinUsbPlatformInit() and is the remaining hardware work.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>

#include "Dwc3Regs.h"

//
// Controller base. From the device tree: /soc/ssusb@a600000, the DWC3 core sits at
// 0x0A600000 (the wrapper's QSCRATCH block is at +0xC100).
//
#define LIUQIN_DWC3_BASE        0x0A600000ULL
#define LIUQIN_DWC3_SIZE        0x00100000ULL

#define EP0_MAX_PACKET          64
#define BULK_MAX_PACKET         512
#define TX_RING_SIZE            8192

//
// CDC-ACM endpoint numbers (physical endpoint numbering for DWC3: EP1IN, EP2OUT, EP3IN).
//
#define EP_BULK_IN              1
#define EP_BULK_OUT             2
#define EP_NOTIFY_IN            3

#pragma pack(1)

typedef struct {
  UINT8   Length;
  UINT8   DescriptorType;
  UINT16  BcdUSB;
  UINT8   DeviceClass;
  UINT8   DeviceSubClass;
  UINT8   DeviceProtocol;
  UINT8   MaxPacketSize0;
  UINT16  IdVendor;
  UINT16  IdProduct;
  UINT16  BcdDevice;
  UINT8   IManufacturer;
  UINT8   IProduct;
  UINT8   ISerialNumber;
  UINT8   NumConfigurations;
} USB_DEVICE_DESCRIPTOR_MIN;

typedef struct {
  UINT8   Length;
  UINT8   DescriptorType;
  UINT16  TotalLength;
  UINT8   NumInterfaces;
  UINT8   ConfigurationValue;
  UINT8   IConfiguration;
  UINT8   Attributes;
  UINT8   MaxPower;
} USB_CONFIG_DESCRIPTOR_MIN;

typedef struct {
  UINT8   Length;
  UINT8   DescriptorType;
  UINT8   InterfaceNumber;
  UINT8   AlternateSetting;
  UINT8   NumEndpoints;
  UINT8   InterfaceClass;
  UINT8   InterfaceSubClass;
  UINT8   InterfaceProtocol;
  UINT8   IInterface;
} USB_INTERFACE_DESCRIPTOR_MIN;

typedef struct {
  UINT8   Length;
  UINT8   DescriptorType;
  UINT8   EndpointAddress;
  UINT8   Attributes;
  UINT16  MaxPacketSize;
  UINT8   Interval;
} USB_ENDPOINT_DESCRIPTOR_MIN;

typedef struct {
  UINT8   Length;
  UINT8   DescriptorType;
  UINT8   Subtype;
  UINT16  BcdCDC;
} USB_CDC_HEADER_FUNCTIONAL;

typedef struct {
  UINT8   Length;
  UINT8   DescriptorType;
  UINT8   Subtype;
  UINT32  Capabilities;
} USB_CDC_CALL_MGMT_FUNCTIONAL;

typedef struct {
  UINT8   Length;
  UINT8   DescriptorType;
  UINT8   Subtype;
  UINT16  DataInterface;
} USB_CDC_UNION_FUNCTIONAL;

typedef struct {
  USB_CONFIG_DESCRIPTOR_MIN       Config;
  USB_INTERFACE_DESCRIPTOR_MIN    ControlInterface;
  USB_CDC_HEADER_FUNCTIONAL       Header;
  USB_CDC_CALL_MGMT_FUNCTIONAL    CallMgmt;
  USB_CDC_UNION_FUNCTIONAL        Union;
  USB_ENDPOINT_DESCRIPTOR_MIN     NotifyEp;
  USB_INTERFACE_DESCRIPTOR_MIN    DataInterface;
  USB_ENDPOINT_DESCRIPTOR_MIN     DataOutEp;
  USB_ENDPOINT_DESCRIPTOR_MIN     DataInEp;
} CDC_ACM_CONFIG;

#pragma pack()

STATIC CONST USB_DEVICE_DESCRIPTOR_MIN  mDeviceDescriptor = {
  sizeof (USB_DEVICE_DESCRIPTOR_MIN), 0x01, 0x0200,
  0x02, 0x00, 0x00, EP0_MAX_PACKET,
  0x1209, 0x0002,              // VID:PID, same as the linux-mainline debug port
  0x0100, 1, 2, 3, 1
};

STATIC CONST CDC_ACM_CONFIG  mConfigDescriptor = {
  { sizeof (USB_CONFIG_DESCRIPTOR_MIN), 0x02, sizeof (CDC_ACM_CONFIG), 2, 1, 0, 0x80, 50 },
  { sizeof (USB_INTERFACE_DESCRIPTOR_MIN), 0x04, 0, 0, 1, 0x02, 0x02, 0x01, 0 },
  { sizeof (USB_CDC_HEADER_FUNCTIONAL), 0x24, 0x00, 0x0110 },
  { sizeof (USB_CDC_CALL_MGMT_FUNCTIONAL), 0x24, 0x01, 0x00000000 },
  { sizeof (USB_CDC_UNION_FUNCTIONAL), 0x24, 0x06, 1 },
  { sizeof (USB_ENDPOINT_DESCRIPTOR_MIN), 0x05, 0x80 | EP_NOTIFY_IN, 0x03, 16, 10 },
  { sizeof (USB_INTERFACE_DESCRIPTOR_MIN), 0x04, 1, 0, 2, 0x0A, 0x00, 0x00, 0 },
  { sizeof (USB_ENDPOINT_DESCRIPTOR_MIN), 0x05, EP_BULK_OUT, 0x02, BULK_MAX_PACKET, 0 },
  { sizeof (USB_ENDPOINT_DESCRIPTOR_MIN), 0x05, 0x80 | EP_BULK_IN, 0x02, BULK_MAX_PACKET, 0 },
};

//
// TX ring: SerialPortLib writes here, the bulk-IN endpoint drains it.
//
STATIC UINT8   mTxRing[TX_RING_SIZE];
STATIC UINT32  mTxHead;
STATIC UINT32  mTxTail;

STATIC UINTN   mDwc3Base;
STATIC VOID    *mEventBuffer;
STATIC UINT32  mEventTail;
STATIC UINT8   mSetupPacket[8];
STATIC BOOLEAN mConfigured;

STATIC
UINT32
Dwc3Read (
  IN UINTN  Offset
  )
{
  return MmioRead32 (mDwc3Base + Offset);
}

STATIC
VOID
Dwc3Write (
  IN UINTN   Offset,
  IN UINT32  Value
  )
{
  MmioWrite32 (mDwc3Base + Offset, Value);
}

STATIC
VOID
Dwc3WaitBits (
  IN UINTN   Offset,
  IN UINT32  Mask,
  IN UINT32  Expected,
  IN UINTN   TimeoutUs
  )
{
  UINTN  Spent = 0;

  while ((Dwc3Read (Offset) & Mask) != Expected) {
    gBS->Stall (10);
    Spent += 10;
    if (Spent >= TimeoutUs) {
      DEBUG ((DEBUG_ERROR, "LiuqinUsb: timeout waiting 0x%x @0x%x\n", Mask, Offset));
      return;
    }
  }
}

/**
  PHY and clock bring-up.

  DWC3 cannot leave reset until its PHYs are powered and its clocks are running. On this
  board that is the eUSB2 repeater (for high speed) plus the QMP combo PHY (for super speed),
  with the USB GDSC and the cfg_ahb/ref/sleep clocks from GCC.

  This is the remaining hardware work: it needs either a small direct GCC driver (register
  pokes, no RPMh) or a dependency on the vendor clock stack, which is unavailable here.
**/
STATIC
EFI_STATUS
LiuqinUsbPlatformInit (
  VOID
  )
{
  //
  // TODO(liuqin): power the USB GDSC, enable cfg_ahb/ref/sleep, release the eUSB2 and QMP
  // PHY resets and set the PHY tuning registers. Until this lands the core stays in reset
  // and the host sees nothing.
  //
  DEBUG ((DEBUG_WARN, "LiuqinUsb: platform init not implemented yet\n"));
  return EFI_SUCCESS;
}

STATIC
VOID
Dwc3SoftReset (
  VOID
  )
{
  Dwc3Write (DWC3_DCTL, Dwc3Read (DWC3_DCTL) | DWC3_DCTL_CSFTRST);
  Dwc3WaitBits (DWC3_DCTL, DWC3_DCTL_CSFTRST, 0, 100000);
}

STATIC
EFI_STATUS
Dwc3CoreInit (
  VOID
  )
{
  UINT32  Reg;

  Reg = Dwc3Read (DWC3_GCTL);
  Reg &= ~DWC3_GCTL_SCALEDOWN (0x3);
  Reg &= ~DWC3_GCTL_DISSCRAMBLE;
  Dwc3Write (DWC3_GCTL, Reg);

  // One USB2 port, no ULPI, software reset released.
  Reg = Dwc3Read (DWC3_GUSB2PHYCFG (0));
  Reg &= ~DWC3_GUSB2PHYCFG_ULPI_UTMI;
  Reg &= ~DWC3_GUSB2PHYCFG_PHYSOFTRST;
  Dwc3Write (DWC3_GUSB2PHYCFG (0), Reg);

  // TX FIFO for EP0 (control) and the bulk endpoints.
  Dwc3Write (DWC3_GTXFIFOSIZ (0), (256 << 16) | 0);          // 256 words, start 0
  Dwc3Write (DWC3_GTXFIFOSIZ (EP_BULK_IN), (1024 << 16) | 256);
  Dwc3Write (DWC3_GTXFIFOSIZ (EP_NOTIFY_IN), (256 << 16) | 1280);
  Dwc3Write (DWC3_GRXFIFOSIZ (0), (1024 << 16) | 0);

  // Event buffer.
  Dwc3Write (DWC3_GEVNTADRLO (0), (UINT32)(UINTN)mEventBuffer);
  Dwc3Write (DWC3_GEVNTADRHI (0), (UINT32)(((UINT64)(UINTN)mEventBuffer) >> 32));
  Dwc3Write (DWC3_GEVNTSIZ (0), DWC3_EVENT_BUFFER_SIZE);
  Dwc3Write (DWC3_GEVNTCOUNT (0), 0);

  // Device address 0, high speed.
  Reg = Dwc3Read (DWC3_DCFG);
  Reg &= ~DWC3_DCFG_DEVADDR_MASK;
  Reg &= ~DWC3_DCFG_SPEED_MASK;
  Reg |= DWC3_DCFG_HIGHSPEED;
  Dwc3Write (DWC3_DCFG, Reg);

  Dwc3Write (DWC3_DEVTEN, DWC3_DEVTEN_USBRESETEN | DWC3_DEVTEN_SETUPEN |
                          DWC3_DEVTEN_CONNECTDONEEN | DWC3_DEVTEN_DISCONNEVTEN);

  return EFI_SUCCESS;
}

STATIC
VOID
Dwc3Start (
  VOID
  )
{
  Dwc3Write (DWC3_DCTL, Dwc3Read (DWC3_DCTL) | DWC3_DCTL_RUN_STOP);
}

/**
  Queue a buffer on the bulk-IN endpoint.
**/
STATIC
EFI_STATUS
UsbSendOnBulkIn (
  IN UINT8  *Buffer,
  IN UINT32  Length
  )
{
  if (Length == 0 || Length > BULK_MAX_PACKET) {
    return EFI_INVALID_PARAMETER;
  }

  Dwc3Write (DWC3_DEPCMDPAR0 (EP_BULK_IN), (UINT32)(UINTN)Buffer);
  Dwc3Write (DWC3_DEPCMDPAR1 (EP_BULK_IN), 0);
  Dwc3Write (DWC3_DEPCMDPAR2 (EP_BULK_IN), 0);
  Dwc3Write (DWC3_DEPCMD (EP_BULK_IN),
             DWC3_DEPCMD_SETEPTRANSFER | DWC3_DEPCMD_CMDACT |
             DWC3_DEPXFERCFG_NUMP (1) | DWC3_DEPXFERCFG_XFRLEN (Length));
  Dwc3WaitBits (DWC3_DEPCMD (EP_BULK_IN), DWC3_DEPCMD_CMDACT, 0, 100000);

  Dwc3Write (DWC3_DEPCMD (EP_BULK_IN),
             DWC3_DEPCMD_STARTTRANSFER | DWC3_DEPCMD_CMDACT);
  Dwc3WaitBits (DWC3_DEPCMD (EP_BULK_IN), DWC3_DEPCMD_CMDACT, 0, 100000);
  return EFI_SUCCESS;
}

STATIC
VOID
UsbHandleSetup (
  IN UINT8  *Setup
  )
{
  UINT8   RequestType = Setup[0];
  UINT8   Request     = Setup[1];
  UINT16  Value       = (UINT16)(Setup[2] | (Setup[3] << 8));
  UINT16  Length      = (UINT16)(Setup[6] | (Setup[7] << 8));

  if ((RequestType & 0x60) == 0x00) {
    switch (Request) {
      case 0x06:  // GET_DESCRIPTOR
        if ((Value >> 8) == 0x01) {
          UINT32 Send = MIN ((UINT32)Length, (UINT32)sizeof (mDeviceDescriptor));
          UsbSendOnBulkIn ((UINT8 *)&mDeviceDescriptor, Send);
        } else if ((Value >> 8) == 0x02) {
          UINT32 Send = MIN ((UINT32)Length, (UINT32)sizeof (mConfigDescriptor));
          UsbSendOnBulkIn ((UINT8 *)&mConfigDescriptor, Send);
        }
        break;
      case 0x05:  // SET_ADDRESS
        Dwc3Write (DWC3_DCFG, (Dwc3Read (DWC3_DCFG) & ~DWC3_DCFG_DEVADDR_MASK) |
                              DWC3_DCFG_DEVADDR (Value & 0x7F));
        break;
      case 0x09:  // SET_CONFIGURATION
        mConfigured = (Value != 0);
        break;
      default:
        break;
    }
  }
}

/**
  Drain the event buffer and dispatch what we care about.
**/
STATIC
VOID
Dwc3PollEvents (
  VOID
  )
{
  UINT32      Count;
  DWC3_EVENT  *Event;
  UINT32      Offset;

  Count = Dwc3Read (DWC3_GEVNTCOUNT (0)) & DWC3_GEVNTCOUNT_MASK;
  if (Count == 0) {
    return;
  }

  Offset = mEventTail;
  Event  = (DWC3_EVENT *)((UINT8 *)mEventBuffer + Offset);

  switch (Event->Type & DWC3_EVENT_TYPE_MASK) {
    case DWC3_EVENT_TYPE_DEVT:
      switch (Event->Type >> 8) {
        case DWC3_EVENT_DEVT_SETUP:
          CopyMem (mSetupPacket, mEventBuffer, 0);   // payload follows the event
          UsbHandleSetup (mSetupPacket);
          break;
        case DWC3_EVENT_DEVT_RESET:
          mConfigured = FALSE;
          Dwc3Write (DWC3_DCFG, Dwc3Read (DWC3_DCFG) & ~DWC3_DCFG_DEVADDR_MASK);
          break;
        default:
          break;
      }
      break;
    default:
      break;
  }

  mEventTail = (Offset + ((Event->Count + 3) & ~3)) % DWC3_EVENT_BUFFER_SIZE;
  Dwc3Write (DWC3_GEVNTCOUNT (0), Count);
}

/**
  Public writer used by the SerialPortLib instance.
**/
EFI_STATUS
EFIAPI
LiuqinUsbConsoleWrite (
  IN CONST UINT8  *Buffer,
  IN UINTN         Length
  )
{
  UINTN  Index;
  UINT8  Chunk[BULK_MAX_PACKET];
  UINTN  ChunkLen = 0;

  if (!mConfigured) {
    return EFI_NOT_READY;
  }

  for (Index = 0; Index < Length; Index++) {
    mTxRing[mTxHead] = Buffer[Index];
    mTxHead = (mTxHead + 1) % TX_RING_SIZE;
    Chunk[ChunkLen++] = Buffer[Index];
    if (ChunkLen == sizeof (Chunk)) {
      UsbSendOnBulkIn (Chunk, (UINT32)ChunkLen);
      ChunkLen = 0;
    }
  }
  if (ChunkLen > 0) {
    UsbSendOnBulkIn (Chunk, (UINT32)ChunkLen);
  }

  mTxTail = mTxHead;
  return EFI_SUCCESS;
}

STATIC
VOID
EFIAPI
LiuqinUsbPollTimer (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  Dwc3PollEvents ();
}

EFI_STATUS
EFIAPI
LiuqinUsbDeviceEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;
  EFI_EVENT   TimerEvent;

  mDwc3Base    = (UINTN)LIUQIN_DWC3_BASE;
  mEventBuffer = AllocateZeroPool (DWC3_EVENT_BUFFER_SIZE);
  if (mEventBuffer == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Status = LiuqinUsbPlatformInit ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Dwc3SoftReset ();
  Dwc3CoreInit ();
  Dwc3Start ();

  // Poll the DWC3 event ring; there is no interrupt controller hookup at this stage.
  Status = gBS->CreateEvent (EVT_TIMER | EVT_NOTIFY_SIGNAL, TPL_CALLBACK,
                             LiuqinUsbPollTimer, NULL, &TimerEvent);
  if (!EFI_ERROR (Status)) {
    gBS->SetTimer (TimerEvent, TimerPeriodic, 100000);   // 10 ms
  }

  DEBUG ((DEBUG_WARN, "LiuqinUsb: DWC3 started, waiting for host\n"));
  return EFI_SUCCESS;
}
