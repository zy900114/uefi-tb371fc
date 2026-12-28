##
#  Copyright (c) 2011 - 2022, ARM Limited. All rights reserved.
#  Copyright (c) 2014, Linaro Limited. All rights reserved.
#  Copyright (c) 2015 - 2020, Intel Corporation. All rights reserved.
#  Copyright (c) 2018, Bingxing Wang. All rights reserved.
#  Copyright (c) Microsoft Corporation.
#
#  SPDX-License-Identifier: BSD-2-Clause-Patent
##

[Defines]
  PLATFORM_NAME                  = tb371fc
  PLATFORM_GUID                  = A7C4E9B2-3D51-4F08-9A6E-72B1C0D5E843
  PLATFORM_VERSION               = 0.1
  DSC_SPECIFICATION              = 0x00010005
  OUTPUT_DIRECTORY               = Build/tb371fcPkg
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = RELEASE|DEBUG
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = tb371fcPkg/tb371fc.fdf
  USE_CUSTOM_DISPLAY_DRIVER      = 0

  #
  # 0 = SM8250
  # 1 = SM8250-AB
  # 2 = SM8250-AC
  #
  SOC_TYPE                       = 2

!include KonaPkg/KonaPkg.dsc.inc

[PcdsFixedAtBuild]
  #
  # DDR Memory
  #
  gArmTokenSpaceGuid.PcdSystemMemoryBase|0x80000000

  #
  # UEFI Stack
  #
  gArmPlatformTokenSpaceGuid.PcdCPUCoresStackBase|0x9FF90000
  gArmPlatformTokenSpaceGuid.PcdCPUCorePrimaryStackSize|0x40000

  #
  # SMBIOS
  #
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemManufacturer|"Lenovo"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemModel|"Xiaoxin Pad Pro 12.7 2023"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailModel|"tb371fc"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailSku|"TB371FC"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemBoardModel|"Xiaoxin Pad Pro 12.7 2023"

  #
  # Simple Frame Buffer
  #
  # Measured on physical TB371FC (cyjin-yl/UniXNU-tb371fc ROUTE_A first light):
  # framebuffer 0x9c000000, 2944x1840, stride 11776 (BGRX32).
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferWidth|2944
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferHeight|1840
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferColorDepth|32

  #
  # Platform PEI
  #
  gQcomPkgTokenSpaceGuid.PcdPlatformType|"LA"

  #
  # Debug and Version
  #
  gEfiMdeModulePkgTokenSpaceGuid.PcdFirmwareVersionString|L"TB371FC UniXNU"
!if $(TARGET) == DEBUG
  # Keep firmware warnings/errors and UniXNU's default DEBUG_INFO messages.
  gEfiMdePkgTokenSpaceGuid.PcdDebugPrintErrorLevel|0x80000042
  gUniXNUPkgTokenSpaceGuid.PcdUniXNUDebugLevel|0x00000040
!else
  gEfiMdePkgTokenSpaceGuid.PcdDebugPrintErrorLevel|0x80000000
  gUniXNUPkgTokenSpaceGuid.PcdUniXNUDebugLevel|0
!endif
  gUniXNUPkgTokenSpaceGuid.PcdUniXNUDeviceModel|"tb371fc"
!ifdef TB371FC_MENU_DIAGNOSTIC
!if $(TB371FC_MENU_DIAGNOSTIC) == 1
  # Explicit diagnostic policy for both built-in and loaded configurations.
  gUniXNUPkgTokenSpaceGuid.PcdUniXNUBuiltinMenuWaitForInput|TRUE
  gUniXNUPkgTokenSpaceGuid.PcdUniXNUDiagnosticMenuHold|TRUE
!endif
!endif
  gAdvLoggerPkgTokenSpaceGuid.PcdAdvancedLoggerPages|0x100
  gAdvLoggerPkgTokenSpaceGuid.PcdAdvancedLoggerBase|0x00000000
  gEfiMdeModulePkgTokenSpaceGuid.PcdEmuVariableNvModeEnable|TRUE
  gEfiMdeModulePkgTokenSpaceGuid.PcdCapsuleInRamSupport|FALSE

[PcdsFeatureFlag]
  gEfiMdeModulePkgTokenSpaceGuid.PcdSupportUpdateCapsuleReset|FALSE
  gEfiMdeModulePkgTokenSpaceGuid.PcdSupportProcessCapsuleAtRuntime|FALSE

[LibraryClasses.common]
  Tb371fcR35CodecLib|tb371fcPkg/Library/Tb371fcR35CodecLib/Tb371fcR35CodecLib.inf
  MemoryMapLib|tb371fcPkg/Library/MemoryMapLib/MemoryMapLib.inf
  RamLogLib|tb371fcPkg/Library/Tb371fcRamLogLib/Tb371fcRamLogLib.inf
  SerialPortLib|tb371fcPkg/Library/Tb371fcFrameBufferSerialPortLib/FrameBufferSerialPortLib.inf
  ConfigurationMapLib|tb371fcPkg/Library/ConfigurationMapLib/ConfigurationMapLib.inf
  UniXNULib|UniXNUPkg/Library/UniXNULib/UniXNULib.inf
  FdtLib|MdePkg/Library/BaseFdtLib/BaseFdtLib.inf
  DebugLib|MdePkg/Library/BaseDebugLibSerialPort/BaseDebugLibSerialPort.inf
  AdvancedLoggerHdwPortLib|AdvLoggerPkg/Library/AdvancedLoggerHdwPortLib/AdvancedLoggerHdwPortLib.inf
  AdvancedLoggerAccessLib|AdvLoggerPkg/Library/AdvancedLoggerAccessLib/AdvancedLoggerAccessLib.inf
  QrEncoderLib|MsGraphicsPkg/Library/QrEncoderLib/QrEncoderLib.inf
  AssertLib|AdvLoggerPkg/Library/AssertLib/AssertLib.inf

[LibraryClasses.common.SEC]
  Tb371fcR35RecordLib|tb371fcPkg/Library/Tb371fcR35RecordLib/Tb371fcR35RecordLib.inf
  EarlyLogSecLib|tb371fcPkg/Library/Tb371fcEarlyLogSecLib/Tb371fcEarlyLogSecLib.inf
  EarlyHandoffLib|tb371fcPkg/Library/Tb371fcEarlyHandoffLib/Tb371fcEarlyHandoffLib.inf
  # The menu stage only publishes its own FV; no inherited XBL protocols.
  PlatformPeiLib|tb371fcPkg/Library/Tb371fcPlatformPeiLib/PlatformPeiLib.inf
  # Sec.c calls BaseDebugLibSerialPortConstructor directly before DXE.
  DebugLib|MdePkg/Library/BaseDebugLibSerialPort/BaseDebugLibSerialPort.inf

[LibraryClasses.common.DXE_CORE]
!if $(TARGET) == DEBUG
  # The DxeCore constructor allocates the log and installs its protocol.
  DebugLib|AdvLoggerPkg/Library/BaseDebugLibAdvancedLogger/BaseDebugLibAdvancedLogger.inf
  AdvancedLoggerLib|AdvLoggerPkg/Library/AdvancedLoggerLib/DxeCore/AdvancedLoggerLib.inf
!else
  DebugLib|MdePkg/Library/BaseDebugLibSerialPort/BaseDebugLibSerialPort.inf
!endif

[LibraryClasses.common.DXE_DRIVER, LibraryClasses.common.UEFI_APPLICATION, LibraryClasses.common.UEFI_DRIVER]
!if $(TARGET) == DEBUG
  DebugLib|AdvLoggerPkg/Library/BaseDebugLibAdvancedLogger/BaseDebugLibAdvancedLogger.inf
  AdvancedLoggerLib|AdvLoggerPkg/Library/AdvancedLoggerLib/Dxe/AdvancedLoggerLib.inf
!endif

[LibraryClasses.common.DXE_RUNTIME_DRIVER]
!if $(TARGET) == DEBUG
  DebugLib|AdvLoggerPkg/Library/BaseDebugLibAdvancedLogger/BaseDebugLibAdvancedLogger.inf
  AdvancedLoggerLib|AdvLoggerPkg/Library/AdvancedLoggerLib/Runtime/AdvancedLoggerLib.inf
!endif

[Components]
  # Built for explicit manual EFI payload entries; never automatically dispatched.
  tb371fcPkg/Application/Tb371fcEarlyLogProbe/Tb371fcEarlyLogProbe.inf
  UniXNUPkg/Application/UniXNU/UniXNU.inf
  UniXNUPkg/Driver/UniXNUDxe/UniXNUDxe.inf
  UniXNUPkg/Driver/UniXNURamDiskDxe/UniXNURamDiskDxe.inf
  UniXNUPkg/Driver/AdvancedLogDxe/AdvancedLogDxe.inf {
    <PcdsFixedAtBuild>
      # QrEncoderLib INFO traces share the panel with the QR image. Keep
      # exporter errors while other modules retain the full boot diagnostics.
      gEfiMdePkgTokenSpaceGuid.PcdDebugPrintErrorLevel|0x80000000
  }
  DarwinBootPkg/Driver/DarwinBoot.inf
  tb371fcPkg/Drivers/Tb371fcInheritedFbDxe/Tb371fcInheritedFbDxe.inf
  tb371fcPkg/Drivers/Tb371fcKeysDxe/Tb371fcKeysDxe.inf
!if $(TARGET) == DEBUG
  tb371fcPkg/Drivers/Tb371fcHandoffDiagnosticsDxe/Tb371fcHandoffDiagnosticsDxe.inf
  tb371fcPkg/Drivers/Tb371fcR35RecordDxe/Tb371fcR35RecordDxe.inf
!endif
  tb371fcPkg/Drivers/Tb371fcIoConsoleBdsDxe/Tb371fcIoConsoleBdsDxe.inf
