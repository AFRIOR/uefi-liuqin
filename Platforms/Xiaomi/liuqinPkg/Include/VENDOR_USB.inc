# liuqin: minimal vendor subset for the USB device-mode stack.
# The full vendor set asserts in CoreDispatcher (EFI_NOT_FOUND), so only the pieces the
# USB function path needs are included here. Add one at a time when something is missing.

# --- platform services the vendor drivers sit on ---
  INF Binaries/liuqin/Modules/ChipInfo/ChipInfo.inf
  INF Binaries/liuqin/Modules/PlatformInfoDxeDriver/PlatformInfoDxeDriver.inf
  INF Binaries/liuqin/Modules/EnvDxe/EnvDxe.inf
  INF Binaries/liuqin/Modules/DALSys/DALSys.inf
  INF Binaries/liuqin/Modules/HWIODxeDriver/HWIODxeDriver.inf
  INF Binaries/liuqin/Modules/SmemDxe/SmemDxe.inf
  INF Binaries/liuqin/Modules/RpmhDxe/RpmhDxe.inf
  INF Binaries/liuqin/Modules/ClockDxe/ClockDxe.inf
  INF Binaries/liuqin/Modules/PmicDxe/PmicDxe.inf
  INF Binaries/liuqin/Modules/PmicGlinkDxe/PmicGlinkDxe.inf
  INF Binaries/liuqin/Modules/GlinkDxe/GlinkDxe.inf
  INF Binaries/liuqin/Modules/IPCCDxe/IPCCDxe.inf
  INF Binaries/liuqin/Modules/NpaDxe/NpaDxe.inf
  INF Binaries/liuqin/Modules/CmdDbDxe/CmdDbDxe.inf
  INF Binaries/liuqin/Modules/ULogDxe/ULogDxe.inf
  INF Binaries/liuqin/Modules/ScmDxeLA/ScmDxeLA.inf
  INF Binaries/liuqin/Modules/TzDxeLA/TzDxeLA.inf
  INF Binaries/liuqin/Modules/ShmBridgeDxe/ShmBridgeDxe.inf
  INF Binaries/liuqin/Modules/QcomWDogDxe/QcomWDogDxe.inf
  INF Binaries/liuqin/Modules/SPMI/SPMI.inf
  INF Binaries/liuqin/Modules/GpiDxe/GpiDxe.inf
  INF Binaries/liuqin/Modules/I2C/I2C.inf
  INF Binaries/liuqin/Modules/DALTLMM/DALTLMM.inf
  INF Binaries/liuqin/Modules/TsensDxe/TsensDxe.inf
  INF Binaries/liuqin/Modules/HALIOMMU/HALIOMMU.inf

# --- the USB function stack itself ---
  INF Binaries/liuqin/Modules/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf
  INF Binaries/liuqin/Modules/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf
  INF Binaries/liuqin/Modules/UsbConfigDxe/UsbConfigDxe.inf
  INF Binaries/liuqin/Modules/UsbDeviceDxe/UsbDeviceDxe.inf
  INF Binaries/liuqin/Modules/UsbInitDxe/UsbInitDxe.inf

# --- display chain: GOP + text console so BDS and the boot manager can draw ---
  INF Binaries/liuqin/Modules/DisplayDxe/DisplayDxe.inf
  INF Binaries/liuqin/Modules/FontDxe/FontDxe.inf
  INF Binaries/liuqin/Modules/GraphicsConsoleDxe/GraphicsConsoleDxe.inf
  INF Binaries/liuqin/Modules/ConPlatformDxe/ConPlatformDxe.inf
  INF Binaries/liuqin/Modules/ConSplitterDxe/ConSplitterDxe.inf
  INF Binaries/liuqin/Modules/EnglishDxe/EnglishDxe.inf
  INF Binaries/liuqin/Modules/PrintDxe/PrintDxe.inf
  INF Binaries/liuqin/Modules/HiiDatabase/HiiDatabase.inf
  INF Binaries/liuqin/Modules/FeatureEnablerDxe/FeatureEnablerDxe.inf
