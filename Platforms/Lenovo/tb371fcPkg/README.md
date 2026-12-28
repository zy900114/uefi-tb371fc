# TB371FC Platform Package (`tb371fcPkg`)

联想小新 Pad Pro 12.7 2023（`TB371FC` / `spinel` / SM8250 / 8 GiB）的 Mu-Silicium UEFI 板级包，
派生自 `Denis0x00/uefi-j716f` 的 `j716fPkg`（BSD-2-Clause-Patent）。

## 模块

- **`tb371fc.dsc` / `tb371fc.fdf`**：平台描述与 FD 布局（`SILICIUM_UEFI.fd`，基址 `0xCE000000` / 7 MiB 为占位，需真机确认）。
- **`DeviceBuild.py`**：stuart / edk2-platforms 构建入口，包名 `tb371fcPkg`，scope `tb371fc`。
- **`Drivers/Tb371fcInheritedFbDxe`**：发布 ABL 继承的 framebuffer GOP；候选 `2880x1800 BGRX32 @0x9C000000`，扫描输出未验证。
- **`Drivers/Tb371fcKeysDxe`**：轮询 PM8150/PM8150B SPMI PON 按键（Power / Vol+ / Vol-）供 UEFI 菜单使用。
- **`Drivers/Tb371fcIoConsoleBdsDxe`**：连接图形控制台、RAM disk FAT 卷、`DarwinBoot` 与 `UniXNU` 启动应用。
- **`Library/MemoryMapLib`**：SM8250 / TB371FC 物理内存映射；`High RAM` 按 8 GiB SKU 填候选值，需实测。
- **`Library/Tb371fcFrameBufferSerialPortLib`**：SEC/DXE 早期 framebuffer 文本控制台。
- **`Library/ConfigurationMapLib`**：高通平台配置映射描述符。
- **`Include/ENTRY_V15_APRIORI.inc` / `ENTRY_V15_DXE.inc`**：DXE 调度顺序，包含 `UniXNURamDiskDxe`、`DiskIoDxe`、`FatPkg`、`DarwinBoot` 与 `UniXNU`。
- `Application/Tb371fcEarlyLogProbe`、`Library/Tb371fcEarlyHandoffLib`、`Library/Tb371fcR35*`：
  派生自 j716f 的早期日志与交接机制，板级地址与 GUID 需复核或裁剪。

## 待验证

详见仓库根目录 [README.md](../../../../README.md)。切勿在未实测内存映射与 FD 布局前编译刷写。
