# 构建说明

## 目标

- 插件：`s5afe.s5p`
- ABI：Luminol S5P3 / ABI v3
- 目标：Panasonic Lumix DC-S5 / DC-S5D，MC801 V2.90

## 依赖

- Luminol SDK
  - `sdk/include/s5_plugin_abi.h`
  - `sdk/include/common/s5_common.h`
  - `sdk/include/generated/s5_plugin.ld`
- Luminol `tools/build_devkit.py`
- `arm-none-eabi-gcc`，已测试版本：15.2.1
- Python 3

本仓库不包含 Luminol 源码和工具链。请先准备 Luminol 源码树。

## 目录

```text
s5afe/
├─ src/
│  ├─ s5afe.c
│  ├─ af_shim.h
│  └─ s5afe_inc/
│     └─ p_af_impl.inc
├─ bin/
├─ build_s5afe/     # 构建时创建
└─ dist/            # 输出目录
```

## 构建

在仓库根目录执行，将路径替换为你的 Luminol 和 ARM 工具链位置：

```python
from pathlib import Path
import sys

repo = Path("path/to/Luminol")
arm = Path("path/to/xpack-arm-none-eabi-gcc/bin")

sys.path.insert(0, str(repo / "tools"))
import build_devkit

src = Path("src/s5afe.c")
linker = repo / "sdk/include/generated/s5_plugin.ld"
build_dir = Path("build_s5afe")
out_dir = Path("dist")

build_dir.mkdir(exist_ok=True)
out_dir.mkdir(exist_ok=True)

result = build_devkit.build_s5p_plugin(
    arm,
    src,
    linker,
    build_dir,
    out_dir,
)
print(result)
```

成功时会生成：

```text
dist/s5afe.s5p
```

构建校验值：

```text
total_bytes = 14,776
payload_bytes = 13,248
bss_bytes = 1,328
reloc_count = 374
max_stack_bytes = 440
```

预编译插件 SHA-256：

```text
fce6d6df311f79c2d60dbbc271e17a71c3fa7a1f2fcfd5f9ae4680d6943c5bf7
```

源码编译后的哈希可能随工具链和构建路径变化；大小和功能应一致。

## 入口与依赖

- 插件入口：`src/s5afe.c` 的 `s5_plugin_entry()`
- 传输给 Luminol ABI：`src/af_shim.h`
- AF 实现：`src/s5afe_inc/p_af_impl.inc`

`src/s5afe_inc/p_af_impl.inc` 保留了上游 all-in-one AI 代码框架，但本版本：

- `af_cdnn_sd_en = 0`
- 不提供 AI 模型选择 UI
- 不读取 `S5_AF` 模型
- 不修改 `S5_AF` 目录

如需整合到其他插件，请先阅读 `docs/INTEGRATION_zh.md`。不要把 `s5afe.c` 和 `p_af_impl.inc` 直接重复 include 到多个编译单元。
