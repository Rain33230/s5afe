# Contributing

欢迎提交 issue 和 PR。

## 提交前

- 确认目标是 DC-S5 / DC-S5D、MC801 V2.90 和 Luminol S5P3 / ABI v3。
- 不要提交固件镜像、AI 模型文件、官方相机资源或任何受版权保护的素材。
- 不要打开 `af_cdnn_sd_en` 后把改动提交到本仓库；本仓库的范围是原版对焦增强。
- 不要同时提交两套 AF 钩子或重复的插件入口。
- 修改 hook 时请在说明中写清：源地址、目标函数、触发条件、回退方式。

## 测试

上机前备份：

```text
MODS\LIST.TXT
MODS\s5afe.s5p
```

测试后记录：

- 机型与固件
- 镜头
- AF 模式（AF-S / AF-C / MF）
- AF-C 增强档位
- AF-S 模式
- 场景和结果

## 许可

提交内容默认以 MIT License 贡献。上游版权和许可不得删除。
