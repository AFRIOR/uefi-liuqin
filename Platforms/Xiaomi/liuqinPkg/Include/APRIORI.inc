// Generated from this unit's vendor UEFI image by import-liuqin-uefi.py.
APRIORI DXE {
  # liuqin: install the text console before anything else. Without ConOut the BDS
  # driver cannot hand off, and the vendor console drivers are all gated behind
  # LIUQIN_VENDOR_HW which is off for this board.
# BISECT-OFF apriori console
  INF MdeModulePkg/Core/Dxe/DxeMain.inf
  INF MdeModulePkg/Universal/PCD/Dxe/Pcd.inf
  INF SiliciumPkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf
  INF ArmPkg/Drivers/ArmPsciMpServicesDxe/ArmPsciMpServicesDxe.inf
  INF MdeModulePkg/Universal/ReportStatusCodeRouter/RuntimeDxe/ReportStatusCodeRouterRuntimeDxe.inf
  INF MdeModulePkg/Universal/StatusCodeHandler/RuntimeDxe/StatusCodeHandlerRuntimeDxe.inf
  INF MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf
  INF ArmPkg/Drivers/CpuDxe/CpuDxe.inf
  INF ArmPkg/Drivers/ArmGicDxe/ArmGicDxe.inf
  INF EmbeddedPkg/MetronomeDxe/MetronomeDxe.inf
  INF ArmPkg/Drivers/TimerDxe/TimerDxe.inf

!if $(LIUQIN_VENDOR_HW) == 1
  INF Binaries/liuqin/Modules/EnvDxe/EnvDxe.inf
  INF Binaries/liuqin/Modules/VerifiedBootDxe/VerifiedBootDxe.inf
  INF Binaries/liuqin/Modules/ShmBridgeDxe/ShmBridgeDxe.inf
  INF Binaries/liuqin/Modules/ScmDxeLA/ScmDxeLA.inf
  INF Binaries/liuqin/Modules/TzDxeLA/TzDxeLA.inf
  INF Binaries/liuqin/Modules/QcomWDogDxe/QcomWDogDxe.inf
  INF Binaries/liuqin/Modules/ChipInfo/ChipInfo.inf
  INF Binaries/liuqin/Modules/IPCCDxe/IPCCDxe.inf
  INF Binaries/liuqin/Modules/GlinkDxe/GlinkDxe.inf
  INF Binaries/liuqin/Modules/PlatformInfoDxeDriver/PlatformInfoDxeDriver.inf
  INF Binaries/liuqin/Modules/ProjectInfoDxe/ProjectInfoDxe.inf
  INF Binaries/liuqin/Modules/DALSys/DALSys.inf
  INF Binaries/liuqin/Modules/HALIOMMU/HALIOMMU.inf
  INF Binaries/liuqin/Modules/HWIODxeDriver/HWIODxeDriver.inf
  INF Binaries/liuqin/Modules/I2C/I2C.inf
  INF Binaries/liuqin/Modules/DALTLMM/DALTLMM.inf
  INF Binaries/liuqin/Modules/PmicDxe/PmicDxe.inf
  INF Binaries/liuqin/Modules/DevicePathDxe/DevicePathDxe.inf
  INF Binaries/liuqin/Modules/DiskIoDxe/DiskIoDxe.inf
  INF Binaries/liuqin/Modules/PartitionDxe/PartitionDxe.inf
  INF Binaries/liuqin/Modules/Fat/Fat.inf
  INF Binaries/liuqin/Modules/EnglishDxe/EnglishDxe.inf
  INF Binaries/liuqin/Modules/FvSimpleFileSystem/FvSimpleFileSystem.inf
  INF Binaries/liuqin/Modules/UFSDxe/UFSDxe.inf
  INF Binaries/liuqin/Modules/CmdDbDxe/CmdDbDxe.inf
  INF Binaries/liuqin/Modules/PwrUtilsDxe/PwrUtilsDxe.inf
  INF Binaries/liuqin/Modules/RpmhDxe/RpmhDxe.inf
  INF Binaries/liuqin/Modules/NpaDxe/NpaDxe.inf
  INF Binaries/liuqin/Modules/ULogDxe/ULogDxe.inf
  INF Binaries/liuqin/Modules/VcsDxe/VcsDxe.inf
  INF Binaries/liuqin/Modules/ClockDxe/ClockDxe.inf
  INF Binaries/liuqin/Modules/SPMI/SPMI.inf
  INF Binaries/liuqin/Modules/ICBDxe/ICBDxe.inf
  INF Binaries/liuqin/Modules/SmemDxe/SmemDxe.inf
  INF Binaries/liuqin/Modules/QcomBds/QcomBds.inf
  INF Binaries/liuqin/Modules/QcomChargerApp/QcomChargerApp.inf
  INF Binaries/liuqin/Modules/MiTokenDxe/MiTokenDxe.inf
  INF Binaries/liuqin/Modules/SimpleTextInOutSerial/SimpleTextInOutSerial.inf
  INF Binaries/liuqin/Modules/PrintDxe/PrintDxe.inf
  INF Binaries/liuqin/Modules/ConPlatformDxe/ConPlatformDxe.inf
  INF Binaries/liuqin/Modules/ConSplitterDxe/ConSplitterDxe.inf
  INF Binaries/liuqin/Modules/GraphicsConsoleDxe/GraphicsConsoleDxe.inf
  INF Binaries/liuqin/Modules/CPRDxe/CPRDxe.inf
  INF Binaries/liuqin/Modules/GpiDxe/GpiDxe.inf
  INF Binaries/liuqin/Modules/SPI/SPI.inf
  INF Binaries/liuqin/Modules/SdccDxe/SdccDxe.inf
  INF Binaries/liuqin/Modules/FeatureEnablerDxe/FeatureEnablerDxe.inf
  INF Binaries/liuqin/Modules/DisplayDxe/DisplayDxe.inf
  INF Binaries/liuqin/Modules/ButtonsDxe/ButtonsDxe.inf
  INF Binaries/liuqin/Modules/ChargerExDxe/ChargerExDxe.inf
  INF Binaries/liuqin/Modules/PmicGlinkDxe/PmicGlinkDxe.inf
  INF Binaries/liuqin/Modules/QcomChargerDxeLA/QcomChargerDxeLA.inf
  INF Binaries/liuqin/Modules/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf
  INF Binaries/liuqin/Modules/TsensDxe/TsensDxe.inf
  INF Binaries/liuqin/Modules/LimitsDxe/LimitsDxe.inf
  INF Binaries/liuqin/Modules/DDRInfoDxe/DDRInfoDxe.inf
  INF Binaries/liuqin/Modules/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf
  INF Binaries/liuqin/Modules/XhciPciEmulation/XhciPciEmulation.inf
  INF Binaries/liuqin/Modules/XhciDxe/XhciDxe.inf
  INF Binaries/liuqin/Modules/UsbBusDxe/UsbBusDxe.inf
  INF Binaries/liuqin/Modules/UsbKbDxe/UsbKbDxe.inf
  INF Binaries/liuqin/Modules/UsbMassStorageDxe/UsbMassStorageDxe.inf
  INF Binaries/liuqin/Modules/UsbMsdDxe/UsbMsdDxe.inf
  INF Binaries/liuqin/Modules/UsbDeviceDxe/UsbDeviceDxe.inf
  INF Binaries/liuqin/Modules/UsbConfigDxe/UsbConfigDxe.inf
  INF Binaries/liuqin/Modules/UsbInitDxe/UsbInitDxe.inf
  INF Binaries/liuqin/Modules/UCDxe/UCDxe.inf
  INF Binaries/liuqin/Modules/RngDxe/RngDxe.inf
  INF Binaries/liuqin/Modules/PILDxe/PILDxe.inf
  INF Binaries/liuqin/Modules/PILProxyDxe/PILProxyDxe.inf
  INF Binaries/liuqin/Modules/SecRSADxe/SecRSADxe.inf
  INF Binaries/liuqin/Modules/ASN1X509Dxe/ASN1X509Dxe.inf
  INF Binaries/liuqin/Modules/SPSSDxe/SPSSDxe.inf
  INF Binaries/liuqin/Modules/FvDxe/FvDxe.inf
  INF Binaries/liuqin/Modules/ParserDxe/ParserDxe.inf
  INF Binaries/liuqin/Modules/SerialPortDxe/SerialPortDxe.inf
!endif
}
