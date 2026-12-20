# Changelog

## v0.3.3 — 2026-12-18

- V-Log / V-Log L：停用“快速对焦”的 S2 单向加速
- V-Log：停用“快速对焦 / 均衡”的 S3 马达提速
- V-Log：给“快速对焦 / 均衡”增加 S4 高清晰度退出抑制
- 保留 V-Log 自动防拉风箱 / DFD 复活保护
- 保留 v0.3.2 的 AF-S 低反差“多验证一帧”修复
- 插件：`s5afe.s5p`，14,776 B
- SHA-256：`fce6d6df311f79c2d60dbbc271e17a71c3fa7a1f2fcfd5f9ae4680d6943c5bf7`

## v0.3.2

- V-Log / V-Log L 下保留 AF-S 搜索与微步增强
- AF-S 低反差确认每次对焦最多额外验证一帧
- 修复低反差下无限降级导致无法合焦

## v0.3

- “AF 增强”改名“AF-C 增强”
- 新增 AF-C“防拉风箱”档
- 新增 AF-S“稳焦”档
- AF-C / AF-S 按相机实际对焦模式严格隔离
- 适配 Luminol menukey：Luminol 页面打开时暂停 AF 钩子
- 默认：AF-C 均衡、抖动抑制标准、AF-S 关
