##
#  Copyright (c) 2011 - 2022, ARM Limited. All rights reserved.
#  Copyright (c) 2014, Linaro Limited. All rights reserved.
#  Copyright (c) 2015 - 2020, Intel Corporation. All rights reserved.
#  Copyright (c) 2018, Bingxing Wang. All rights reserved.
#  Copyright (c) Microsoft Corporation.
#
#  SPDX-License-Identifier: BSD-2-Clause-Patent
##

################################################################################
#
# Defines Section - statements that will be processed to create a Makefile.
#
################################################################################
[Defines]
  PLATFORM_NAME                  = liuqin
  PLATFORM_GUID                  = 44D83809-B5D7-4B67-BBB3-D43903978B66
  PLATFORM_VERSION               = 0.1
  DSC_SPECIFICATION              = 0x00010005
  OUTPUT_DIRECTORY               = Build/liuqinPkg
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = RELEASE|DEBUG
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = liuqinPkg/liuqin.fdf
  USE_CUSTOM_DISPLAY_DRIVER      = 0

  #
  # 0 = Mu drivers only. The previous stage's display keeps scanning out, so
  #     the boot manager is visible without any vendor hardware driver.
  # 1 = also load the stock vendor hardware drivers (SMEM, clocks, RPMh, UFS,
  #     USB, charger, ...). Their initialization currently blanks the panel.
  #
  LIUQIN_VENDOR_HW                = 0
  DEFINE LIUQIN_VENDOR_USB        = 0
  # Our own DWC3 device-mode CDC-ACM driver. Off by default: it currently hangs
  # the board (an MMIO read to DWC3 stalls the bus), so it needs on-device work.
  DEFINE LIUQIN_USB_DEVICE        = 0
!ifndef LIUQIN_BOOT_GUARD
  DEFINE LIUQIN_BOOT_GUARD         = 0
!endif


!include WaipioPkg/WaipioPkg.dsc.inc

!if ($(USE_CUSTOM_DISPLAY_DRIVER) == 1) && ($(LIUQIN_VENDOR_HW) == 0)
  !error The stock DisplayDxe chain needs LIUQIN_VENDOR_HW = 1
!endif

[PcdsFixedAtBuild]
  #
  # DDR Memory
  #
  gArmTokenSpaceGuid.PcdSystemMemoryBase|0x80000000

  #
  # UEFI Stack
  #
  gArmPlatformTokenSpaceGuid.PcdCPUCoresStackBase|0xA760D000
  gArmPlatformTokenSpaceGuid.PcdCPUCorePrimaryStackSize|0x40000

  #
  # SMBIOS
  #
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemManufacturer|"Xiaomi"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemModel|"liuqin"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailModel|"liuqin"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailSku|"liuqin"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemBoardModel|"liuqin"

  #
  # Simple Frame Buffer
  #
  # Active size from the stock N81A panel XML (HorizontalActive 1800,
  # VerticalActive 2880). Without these the DEBUG frame-buffer log draws
  # nothing after SEC clears "Display Reserved", leaving a black screen.
  # ABL's scan-out stride is assumed equal to the width; unverified.
  #
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferWidth|1800
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferHeight|2880
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferColorDepth|32
  # Scale 3 gives 56 lines. The log wraps, so the screen always shows the
  # newest lines; the platform debug level is left unchanged.
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferFontScale|3
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferDelay|0


  #
  # Platform PEI
  #
  gQcomPkgTokenSpaceGuid.PcdPlatformType|"LA"
!if ($(LIUQIN_VENDOR_HW) == 0) && ($(LIUQIN_VENDOR_USB) == 0)
  # Only skip the XBL HOBs when there are no vendor drivers at all: the vendor
  # platform drivers (SMEM/clock/PMIC/display/UFS/USB) read them.
  # Intermittent stall right after "MMU: enabled" (int-103 photos): PlatformPeim scanned the stock UEFI's leftover FD window and
  # called into its scheduler protocol. Without the stock vendor drivers nothing reads those HOBs.
  gQcomPkgTokenSpaceGuid.PcdBuildXblHobs|FALSE
!endif


[PcdsDynamicDefault]

[LibraryClasses]
!if $(LIUQIN_BOOT_GUARD) == 1
  PlatformSecLib|liuqinPkg/Library/LiuqinPlatformSecLib/LiuqinPlatformSecLib.inf
!endif
  #
  # Memory Libraries
  #
  MemoryMapLib|liuqinPkg/Library/MemoryMapLib/MemoryMapLib.inf
!if $(LIUQIN_VENDOR_HW) == 0
!if $(LIUQIN_BOOT_GUARD) == 0
  PlatformSecLib|liuqinPkg/Library/PlatformSecLib/PlatformSecLib.inf
!endif
!endif

  #
  # QCOM Libraries
  #
  ConfigurationMapLib|liuqinPkg/Library/ConfigurationMapLib/ConfigurationMapLib.inf

[Components]


!if $(LIUQIN_BOOT_GUARD) == 1
  liuqinPkg/Drivers/LiuqinBootGuardDxe/LiuqinBootGuardDxe.inf
!endif
  #
  # ACPI Tables
  #
  UniXNUPkg/Application/UniXNU/UniXNU.inf
  UniXNUPkg/Driver/UniXNUDxe/UniXNUDxe.inf
  liuqinPkg/Drivers/LiuqinDisplayDepexDxe/LiuqinDisplayDepexDxe.inf
  liuqinPkg/Drivers/LiuqinGopLogDxe/LiuqinGopLogDxe.inf
  liuqinPkg/Drivers/LiuqinDxeProbeDxe/LiuqinDxeProbeDxe.inf
  liuqinPkg/Drivers/LiuqinIntfProbeDxe/LiuqinIntfProbeDxe.inf
# BISECT-OFF LiuqinDispccDxe
# BISECT-OFF LiuqinConsoleDxe
!if $(LIUQIN_USB_DEVICE) == 1
  liuqinPkg/Drivers/LiuqinUsbDeviceDxe/LiuqinUsbDeviceDxe.inf
!endif
  liuqinPkg/Drivers/LiuqinBootMemoryDxe/LiuqinBootMemoryDxe.inf
  UniXNUPkg/Driver/UniXNURamDiskDxe/UniXNURamDiskDxe.inf
  liuqinPkg/Drivers/LiuqinKeyInputDxe/LiuqinKeyInputDxe.inf
  DarwinBootPkg/Driver/DarwinBoot.inf

[LibraryClasses]
  UniXNULib|UniXNUPkg/Library/UniXNULib/UniXNULib.inf
  FdtLib|MdePkg/Library/BaseFdtLib/BaseFdtLib.inf

#
# Build options for this board.
# clang's format / incompatible-pointer diagnostics fire on EDK2's own unchanged
# BasePrintLib and DevicePathToText code; relax that class here rather than patching
# shared MdePkg sources.
#
[BuildOptions]
  *_CLANGPDB_AARCH64_CC_FLAGS = -Wno-format -Wno-incompatible-pointer-types

