# liuqin: minimal vendor subset for the USB device-mode stack.
# The full vendor set asserts in CoreDispatcher (EFI_NOT_FOUND), so only the pieces the
# USB function path needs are included here. Add one at a time when something is missing.

# --- platform services the vendor drivers sit on ---
  Binaries/liuqin/Modules/ChipInfo/ChipInfo.inf
  Binaries/liuqin/Modules/PlatformInfoDxeDriver/PlatformInfoDxeDriver.inf
  Binaries/liuqin/Modules/EnvDxe/EnvDxe.inf
  Binaries/liuqin/Modules/DALSys/DALSys.inf
  Binaries/liuqin/Modules/HWIODxeDriver/HWIODxeDriver.inf
  Binaries/liuqin/Modules/SmemDxe/SmemDxe.inf
  Binaries/liuqin/Modules/RpmhDxe/RpmhDxe.inf
  Binaries/liuqin/Modules/ClockDxe/ClockDxe.inf
  Binaries/liuqin/Modules/PmicDxe/PmicDxe.inf
  Binaries/liuqin/Modules/PmicGlinkDxe/PmicGlinkDxe.inf
  Binaries/liuqin/Modules/GlinkDxe/GlinkDxe.inf
  Binaries/liuqin/Modules/IPCCDxe/IPCCDxe.inf
  Binaries/liuqin/Modules/NpaDxe/NpaDxe.inf
  Binaries/liuqin/Modules/RscRtDxe/RscRtDxe.inf
  Binaries/liuqin/Modules/CmdDbDxe/CmdDbDxe.inf
  Binaries/liuqin/Modules/ULogDxe/ULogDxe.inf
  Binaries/liuqin/Modules/ScmDxeLA/ScmDxeLA.inf
  Binaries/liuqin/Modules/TzDxeLA/TzDxeLA.inf
  Binaries/liuqin/Modules/ShmBridgeDxe/ShmBridgeDxe.inf
  Binaries/liuqin/Modules/QcomWDogDxe/QcomWDogDxe.inf
  Binaries/liuqin/Modules/SPMI/SPMI.inf
  Binaries/liuqin/Modules/GpiDxe/GpiDxe.inf
  Binaries/liuqin/Modules/I2C/I2C.inf
  Binaries/liuqin/Modules/DALTLMM/DALTLMM.inf
  Binaries/liuqin/Modules/TsensDxe/TsensDxe.inf
  Binaries/liuqin/Modules/HALIOMMU/HALIOMMU.inf

# --- the USB function stack itself ---
  Binaries/liuqin/Modules/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf
  Binaries/liuqin/Modules/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf
  Binaries/liuqin/Modules/UsbConfigDxe/UsbConfigDxe.inf
  Binaries/liuqin/Modules/UsbDeviceDxe/UsbDeviceDxe.inf
  Binaries/liuqin/Modules/UsbInitDxe/UsbInitDxe.inf
