# S5AFE 原版对焦增强 v0.3.3 整合资料

**整理、移植与 V-Log 修复：Ericlin**  
**联系方式：nashlin0306@gmail.com**

本包用于把 **S5 原版对焦增强 v0.3.3** 移植/整合进其他 Luminol S5P3 插件或固件。
本版只做原厂 AF-C / AF-S 的调校，不包含额外 AI 目标识别模型，不写 `S5_AF` 目录。

- 目标机身：Lumix DC-S5 / DC-S5D
- 固件：MC801 V2.90
- 插件 ABI：Luminol S5P3 / ABI v3
- 插件名：`s5afe`，FOURCC：`S5FE`
- 插件大小：14,776 B
- 插件 SHA-256：`fce6d6df311f79c2d60dbbc271e17a71c3fa7a1f2fcfd5f9ae4680d6943c5bf7`

## 包内文件

本包已包含完整可编译源代码；入口与实现均在 `src/`。

| 路径 | 说明 |
|---|---|
| `src/s5afe.c` | 插件入口、生命周期、菜单、调度、临时 UI 清理 |
| `src/af_shim.h` | 把 all-in-one 的 `AfCoreApi` / `CcState` / `S5AfLiveBus` 接到 Luminol ABI v3 的兼容层 |
| `src/s5afe_inc/p_af_impl.inc` | 原版 AF-C / AF-S 调校实现；从 all-in-one `p_af.c` 裁剪移植 |
| `bin/s5afe.s5p` | 已编译的 v0.3.3 插件 |
| `docs/使用说明_v0.3.3.txt` | 用户向安装/操作说明与原版警告 |
| `docs/V033_源码说明.txt` | 原始源码说明（V-Log 修复点） |
| `CREDITS.txt` | 整理/移植/联系方式/上游署名 |
| `LICENSE_MIT.txt` | 上游 MIT 许可 |
| `manifest.sha256` | 本包文件 SHA-256 |

## 功能

相机菜单 `设置 → 其他 → Luminol → 原版对焦增强` 只有 3 项：

### 1. AF-C 增强

| 值 | 名称 | 默认 |
|---|---|---|
| 0 | 关 | |
| 1 | 视频防抽搐 | |
| 2 | 快速对焦 | |
| 3 | 均衡 | ✅ |
| 4 | 防拉风箱 | |

### 2. 抖动抑制

| 值 | 名称 | 默认 |
|---|---|---|
| 0 | 轻 | |
| 1 | 标准 | ✅ |
| 2 | 强 | |

### 3. AF-S 模式

| 值 | 名称 | 默认 |
|---|---|---|
| 0 | 关 | ✅ |
| 1 | 快速 | |
| 2 | 精细 | |
| 3 | 快速+精细 | |
| 4 | 稳焦 | |

## v0.3.3 的 V-Log 修复

- V-Log / V-Log L 下停用“快速对焦”的 S2 单向加速
- V-Log 下停用“快速对焦 / 均衡”的 S3 马达提速
- V-Log 下给“快速对焦 / 均衡”增加 S4 高清晰度退出抑制
- V-Log 下保留原自动防拉风箱 / DFD 复活保护
- 保留 v0.3.2 的 AF-S 低反差“多验证一帧”修复
- 保留 AF-C / AF-S 模式隔离、UI 打开时暂停 AF 钩子

## 整合时的关键点

1. **一次只保留一个 s5afe 实例**
   - 本源码会注册 AF 钩子。不要再同时启用另一份 `s5afe` / `s5cafe`。
   - 如果合进大的组合插件，请把 `s5afe` 的生命周期合到组合插件里，只调用一次 `paf_core_entry(...)`。

2. **保留入口和卸载路径**
   - `s5aff_on_register` 中调用 `paf_core_entry(&s_core, S5_PCMD_INIT, &s_state)`。
   - 设置变化通过 `s5aff_apply_now()` / `paf_core_entry(... S5_PCMD_APPLY ...)` 应用。
   - `s5aff_on_deinit` 中调用 `paf_core_entry(... S5_PCMD_UNLOAD ...)`，并移除全部 hook。

3. **`af_shim.h` 只在一个编译单元 include**
   - `af_shim.h` 定义了 `static S5AfLiveBus s_af_live_bus`。
   - `s5afe_inc/p_af_impl.inc` 也包含大量 static 实现。
   - 不要把这两个文件同时 include 进多个 `.c`，否则会出现多份内部状态和字符串。

4. **不要打开 AI 模型路径**
   - 本移植保留了 all-in-one p_af 的 AI 代码框架，但 `CcState` 的 `af_cdnn_sd_en` 默认是 0。
   - v0.3.3 的 UI 不提供 AI 主体/模型入口，也不加载 `S5_AF/*.BIN`。
   - 不要把 `af_cdnn_sd_en` 设为非 0；那是 AI 多目标版本，不属于本包的“原版对焦增强”。

5. **菜单集成**
   - 当前菜单项和 item_id 为：
     - `AF-C 增强`：item_id 1
     - `抖动抑制`：item_id 2
     - `AF-S 模式`：item_id 3
   - 菜单页名：`原版对焦增强`
   - 如整合进组合插件，保留这三项即可；UI 项默认值/持久化由 `get_val` / `set_val` 回调完成。

6. **清理和回退**
   - 钩子数量上限：`AF_SHIM_MAX_HOOKS = 64`。
   - `shim_hook_rollback_module` 可按模块回滚。
   - deinit 时必须卸载 UI 定时器、清空 `g_af_ui_is_open_cb`、调用 `UNLOAD`。

7. **依赖**
   - Luminol SDK 的 `s5_plugin_abi.h`
   - Luminol SDK 的 `common/s5_common.h`
   - 本包 `src/af_shim.h`
   - 本包 `src/s5afe_inc/p_af_impl.inc`
   - 链接脚本使用 Luminol 的 `s5_plugin.ld`（或项目对应的 S5P3 链接脚本）

## 重新编译

入口文件是 `src/s5afe.c`。使用 Luminol S5P3 的常规插件构建流程，include 路径需要包含：

```text
本包/src
本包/src/s5afe_inc
Luminol SDK 根目录
Luminol SDK/common 的父目录
```

编译输出应得到与 `bin/s5afe.s5p` 相同的 14,776 B 插件。若用项目内 `tools/build_devkit.py` 的 API，入口参数传 `s5afe.c`、插件 ABI 链接脚本和构建目录即可。

## 版本与风险

- 本版基于 **V2.90** 的固定地址做 hook，固件版本不同会失效。
- V2.90 的 AF 状态机/DFD/镜头控制仍是原厂实现；本插件只改调校。
- 不是刷机，不改 NAND / EEPROM，只改 SD 卡插件文件。
- 实机异常时可在相机菜单把三项都设为“关”，或禁用 `s5afe.s5p` 回退。
- 本项目为测试/研究用途，不作为商业拍摄的稳定性保证。

## 上游来源与许可

- 逻辑来源：Lucas-Qh-Lai `lumix-s5-all-in-one` 的 `plugins/p_af.c`（MIT）。
- 本包是对其裁剪、移植到 Luminol S5P3 的版本；上游版权与 MIT 许可保留在 `LICENSE_MIT.txt`。
