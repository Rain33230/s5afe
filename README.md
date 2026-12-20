# S5AFE — Lumix S5 原版对焦增强

**S5AFE v0.3.3** 是一个面向 Panasonic Lumix **DC-S5 / DC-S5D** 的 Luminol S5P3 对焦增强插件。

它只增强原厂对焦算法，不包含 AI 目标识别模型，不加载 `S5_AF` 模型，不改相机固件。

- 整理、移植、V-Log 修复：**Ericlin**
- 联系：`nashlin0306@gmail.com`
- 插件文件：`s5afe.s5p`
- 插件版本：`v0.3.3`
- 插件大小：`14,776 B`
- SHA-256：`fce6d6df311f79c2d60dbbc271e17a71c3fa7a1f2fcfd5f9ae4680d6943c5bf7`

## 支持范围

| 项目 | 内容 |
|---|---|
| 机身 | DC-S5 / DC-S5D |
| 固件 | MC801 V2.90 |
| 插件 ABI | Luminol S5P3 / ABI v3 |
| 插件名 | `s5afe` |
| 默认 AF-C 增强 | 均衡 |
| 默认抖动抑制 | 标准 |
| 默认 AF-S 模式 | 关 |

> 仅适用于 V2.90。固件升级后硬编码地址可能失效。

## 前置要求

这个插件不是原厂独立插件，必须运行在 **Luminol** 环境中：

- Panasonic Lumix DC-S5 / DC-S5D
- MC801 V2.90 固件
- **Luminol S5P3 / ABI v3 插件运行时**
- Luminol 的 `MODS\LIST.TXT` 插件加载机制
- SD 卡上的 `MODS\s5afe.s5p`

如果相机没有安装 Luminol，或当前环境不支持 S5P3 / ABI v3，插件不会加载，也没有刷机或固件写入能力。

## 兼容与冲突

- 面向 **Luminol S5P3 / ABI v3** 运行时。
- 不要与 `lumix-s5-all-in-one` 的 `S5_AF` 同时启用；两套 AF 接管逻辑会重复 hook。
- 不要同时启用 `s5aff`、`s5afp`、`s5af` 或另一份 `s5afe`。
- 如果使用 `s5cafe` 组合插件，不要再单独启用 `s5afe`。
- 本插件只处理原厂 AF-C / AF-S 调校；不提供 AI 主体识别。

## 功能

菜单：`设置 → 其他 → Luminol → 原版对焦增强`

### AF-C 增强

- 关
- 视频防抽搐
- 快速对焦
- 均衡（默认）
- 防拉风箱

### 抖动抑制

- 轻
- 标准（默认）
- 强

### AF-S 模式

- 关（默认）
- 快速
- 精细
- 快速+精细
- 稳焦

本版 v0.3.3 保留的 V-Log 修复：

- V-Log / V-Log L 下停用“快速对焦”的 S2 单向加速
- V-Log 下停用“快速对焦 / 均衡”的 S3 马达提速
- V-Log 下给“快速对焦 / 均衡”增加 S4 高清晰度退出抑制
- V-Log 下保留自动防拉风箱 / DFD 复活保护
- AF-S 低反差每次对焦最多多验证一帧

## 安装

1. 备份卡上的 `MODS\LIST.TXT` 和现有 AF 插件。
2. 将 `bin/s5afe.s5p` 复制到 SD 卡：

```text
MODS\s5afe.s5p
```

3. 编辑 `MODS\LIST.TXT`，启用 `s5afe.s5p`，并停用其他对焦增强/AI 对焦插件：

```text
s5afe.s5p
# s5aff.s5p
# s5afp.s5p
# s5af.s5p
# s5cafe.s5p
```

4. 安全弹出 SD 卡，插回相机并重启。
5. 进入相机菜单 `设置 → 其他 → Luminol → 原版对焦增强` 调整。

## 不包含什么

- 不包含 AI 主体识别模型
- 不包含 `S5_AF/*.BIN`
- 不包含固件、NAND/EEPROM 修改
- 不包含 `s5aff` / `s5afp` / AI 多目标功能

源码中 `p_af_impl.inc` 保留了上游 AI 代码框架，但 `af_cdnn_sd_en` 默认是 0；v0.3.3 UI 不提供 AI 入口，也不会读取模型文件。

## 源码

```text
src/
├─ s5afe.c
├─ af_shim.h
└─ s5afe_inc/
   └─ p_af_impl.inc
```

- `src/s5afe.c`：插件入口、菜单、生命周期、调度
- `src/af_shim.h`：Luminol S5P3 与 all-in-one AF 实现的兼容层
- `src/s5afe_inc/p_af_impl.inc`：AF-C / AF-S 调校实现

完整整合说明见：

```text
docs/INTEGRATION_zh.md
```

源码使用 Luminol SDK 的 `s5_plugin_abi.h`、`common/s5_common.h` 和 S5P3 链接脚本构建。源码已验证可生成总大小 **14,776 B** 的插件；预编译插件哈希以 `bin/s5afe.s5p` 为准。

完整构建步骤见 `BUILD.md`。

## 验证范围

- 源码构建已验证：总大小 14,776 B、payload 13,248 B、BSS 1,328 B、重定位 374、最大栈 440 B。
- 预编译插件：`bin/s5afe.s5p`，SHA-256 `fce6d6df311f79c2d60dbbc271e17a71c3fa7a1f2fcfd5f9ae4680d6943c5bf7`。
- 不保证在每支镜头、每个对焦模式、每个场景下都优于原厂。
- 没有做长期压力测试；重要拍摄前请换回原厂模式或禁用插件测试。
- 源码重新编译后的二进制哈希可能随工具链和构建路径变化；大小和功能应一致。

## 风险

- 直接 hook 原厂 AF 状态机，实机行为取决于镜头、场景和固件版本。
- 可能对焦异常、拉风箱、AF-S 不合焦。
- 不要和其他 AF 增强或 AI 对焦插件同时启用。
- 出现异常可在相机菜单把三项设为“关”，或从 `MODS\LIST.TXT` 禁用 `s5afe.s5p` 回退。
- 本项目为测试/研究用途，不保证商业拍摄稳定性。
- 不是松下官方项目。

## 上游与协议

- 上游 AF 逻辑：**Lucas-Qh-Lai / Lumix S5 All-in-One Community Contributors**（MIT）
  - https://github.com/Lucas-Qh-Lai/lumix-s5-all-in-one
- Luminol SDK 与插件 ABI：**LumiMod / Luminol**（MIT）
  - https://github.com/LumiMod/Luminol

详细版权与许可声明见 `THIRD_PARTY_NOTICES.md`，MIT 许可全文见 `LICENSE_MIT.txt`。

## 许可

本仓库的移植、修改与文档以 **MIT License** 发布；上游版权与许可保留见 `LICENSE_MIT.txt` 和 `THIRD_PARTY_NOTICES.md`。
