# S5AFE v0.3.3

**Lumix S5 原版对焦增强插件**  
适用：Panasonic Lumix DC-S5 / DC-S5D、MC801 V2.90、Luminol S5P3 / ABI v3。

## 文件

- `bin/s5afe.s5p`
- `src/s5afe.c`
- `src/af_shim.h`
- `src/s5afe_inc/p_af_impl.inc`
- `README.md`
- `BUILD.md`
- `docs/INTEGRATION_zh.md`
- `SHA256SUMS.txt`

## 功能

- AF-C 增强：关 / 视频防抽搐 / 快速对焦 / 均衡 / 防拉风箱
- 抖动抑制：轻 / 标准 / 强
- AF-S 模式：关 / 快速 / 精细 / 快速+精细 / 稳焦

## v0.3.3 修复

- V-Log / V-Log L 下停用“快速对焦”的 S2 单向加速
- V-Log 下停用“快速对焦 / 均衡”的 S3 马达提速
- V-Log 下增加 S4 高清晰度退出抑制
- 保留 V-Log 自动防拉风箱 / DFD 复活保护
- 保留 AF-S 低反差“多验证一帧”修复

## 插件

```text
大小：14,776 B
SHA-256：fce6d6df311f79c2d60dbbc271e17a71c3fa7a1f2fcfd5f9ae4680d6943c5bf7
```

## 风险

这是 V2.90 固定地址 hook，不是官方功能。对焦行为会受镜头、场景、模式影响。使用前备份卡上 `MODS\LIST.TXT`，异常时禁用 `s5afe.s5p` 或把三项设置为“关”。

## 许可

MIT License。保留 Luminol 与 lumix-s5-all-in-one 的上游版权和许可声明。
