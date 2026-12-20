# Security / 安全

本插件会 hook 相机原厂的 AF 状态机，属于高风险的系统级修改。

- 仅用于 DC-S5 / DC-S5D、MC801 V2.90 和 Luminol S5P3 / ABI v3。
- 不修改 NAND / EEPROM，不刷写固件。
- 异常时禁用 `MODS\LIST.TXT` 中的 `s5afe.s5p`，或把三项设置为“关”后重启。
- 测试前备份 `MODS\LIST.TXT`、当前 AF 插件和机身校准备份。

安全问题请联系：

```text
Ericlin
nashlin0306@gmail.com
```

请不要在公开 issue 中粘贴个人机身备份、序列号或校准备份内容。
