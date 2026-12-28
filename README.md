# uefi-tb371fc

联想小新 Pad Pro 12.7 2023（`TB371FC` / `spinel` / SM8250 / 8 GiB）的 Mu-Silicium UEFI 平台仓库骨架，
供 [UniXNU-tb371fc](../UniXNU-tb371fc) 的 Format 2 构建使用。

> **状态：骨架，不可构建、不可刷机。** 所有标为 `REQUIRED` / `CANDIDATE` 的内存与显示数值尚未在真机验证。

## 来源与许可

- 派生自 [Denis0x00/uefi-j716f](https://github.com/Denis0x00/uefi-j716f) 的 `Platforms/Lenovo/j716fPkg`
  （同为联想小新 Pad、SM8250、iPadOS 17.7.11 路线，BSD-2-Clause-Patent），板级标识与数值已按 TB371FC 改造。
- 上游公共层（`Common/Mu`、`Common/Mu_OEM_Sample`、`Mu_Basecore`、`Silicon/Qualcomm`、`Silicon/Silicium`）
  来自 Mu-Silicium / Project Silicium，未包含在本骨架中，需以对应子模块或检出补齐。

## 已确认的 TB371FC 板级事实（来自 stock ZUI 15.0.154 固件）

| 项目 | 值 | 来源 |
| --- | --- | --- |
| `boot_log_region@0` | `0xB0000000` / 512 KiB `no-map` | stock DTB0 |
| `cont_splash_region@9c000000` | `0x9C000000` / 35 MiB | stock DTB0（派生包 `Display Reserved` = `0x9C000000` / 36 MiB） |
| `hyp_region@80000000` | `0x80000000` / 6 MiB | stock DTB0 |
| 面板 | NT36532 3K DSC 视频模式，BOE / 天马，24 bpp | stock DTBO1 `/fragment@39` `/fragment@40` |
| 触摸 | `novatek,NVT-ts-spi`（GENI SPI） | stock DTBO1 `/fragment@70` |
| 按键 | PM8150 / PM8150B SPMI PON（Power / Vol+ / Vol-） | stock DTB0 + DTBO1 |
| 电池 / 充电 | `qcom,pm8150b@2/qcom,qpnp-smb5` | stock DTBO1 |
| Wi-Fi / BT | QCA6390 | stock DTB0 |
| 内存 SKU | 8 GiB（`MemTotal ≈ 7.52 GiB`） | `/proc/meminfo` |

## 必须在真机验证的 `REQUIRED` / `CANDIDATE` 项

1. **内存映射**（`Library/MemoryMapLib/MemoryMapLib.c`）：`High RAM` 暂按 8 GiB 候选 `0xD0000000..0x200000000`，
   `UEFI FD` 基址沿用 j716f 的 `0xCE000000` / 7 MiB 仅作占位；**不 root 原系统**，
   由本包 `Library/Tb371fcEarlyHandoffLib` 在首次启动时记录 ABL 传入的 FDT 与内存描述符后再回填。
2. **framebuffer 几何**（`tb371fc.dsc` + `Drivers/Tb371fcInheritedFbDxe/Tb371fcInheritedFb.c`）：
   候选 `2880x1800 BGRX32 @0x9C000000`，需确认 ABL 实际扫描输出参数（DTBO timing 另报 `1472x1840` 单通道值）。
3. **FD 布局**（`tb371fc.fdf` 与 `DeviceBuild.py` 的 `FD_BASE` / `FD_SIZE` / `FD_BLOCKS`）：需与真机 UEFI 约定一致。
4. **按键 SPMI / GPIO**：`Tb371fcKeysDxe` 沿用 PM8150 PON 模型，需核对 TB371FC 实际按键资源。
5. **`Tb371fcEarlyHandoffLib` / `Tb371fcR35*`**：派生自 j716f 的早期日志与记录机制，板级地址与 GUID 需逐项复核或裁剪。

## 后续步骤

1. 在 Mu-Silicium 工作区中放置本仓库的 `Platforms/Lenovo/tb371fcPkg` 与上游公共层；
2. 用 `DeviceBuild.py` 编译 `SILICIUM_UEFI.fd`，核对 `board.toml` 的 `[firmware]` 配置名与 FD 路径；
3. 在 `UniXNU-tb371fc` 的 `unixnu.local.toml` 中设置 `[build] uefi = "../uefi-tb371fc"`；
4. 实测内存映射后再回填 `board.toml` 的 `[payload.adt] owned_memory_size` 与 `dts/tb371fc.dts` 的 memory 节点。
