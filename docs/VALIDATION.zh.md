[![English](https://img.shields.io/badge/English-Docs-green)](VALIDATION.md)

# 验证与复现

## 静态检查

```bash
python tools/validate_repository.py
```

该检查把文档与 CMake 目标、启动/分发/应用入口链、RAC 关键符号、全部 CMake 源码路径、三套嵌入式工具链、可选 AXK 目标保护、中英文文档配对、语言徽章、本地链接和根许可证绑定起来。

## 隔离构建

要求：CMake 3.25 或更高版本、Ninja 和 `arm-none-eabi` GNU 工具链。

```bash
bash tools/build_ping_pong.sh
# 或构建 STM32F103CBT6 + LR2012 配置：
RADIO=lr2012 bash tools/build_ping_pong.sh
```

脚本把源码复制到唯一临时目录，排除历史构建产物，配置 STM32F103CB + LR1121（或 `RADIO` 指定的射频），构建 `ping_pong`，核验 ELF/BIN/HEX/MAP，输出版本、诊断、内存尺寸、入口地址和 SHA-256，最后清理临时目录。

## 发现与已记录证据

原始树在标准 Ubuntu ARM 工具链中无法配置：纯 C/ASM 工具链文件不必要地链接了系统没有提供的 nano C++ 库。移除这些库并将 CMake 试编译设为静态库后，又发现可选 AXK 源码集缺失；现改为条件注册目标，不伪造源码。

使用 CMake 3.31.10、Ninja 1.10.1 和 ARM GNU Toolchain 10.3.1 对待审树完成两次隔离构建：

- 两次均为同一条 LR11xx 兼容诊断产生的 2 行警告、0 个错误。
- 内存：FLASH 47,020 / 131,072 字节（35.87%）；RAM 7,904 / 20,480 字节（38.59%）。
- 段尺寸：text 46,476；data 544；bss 7,368；总计 54,388 字节。
- ELF：ARM ELF32，入口地址 `0x8005d61`。
- ELF SHA-256（两次相同）：`40a0c1195bec7c9b7875a71e51f60320783b31f7f11ad207be80462afd954a16`。
- BIN SHA-256（两次相同）：`97e83e14df8b227868d1573b88ade724b6c68eb15e95248f14dc581e5d0f870a`。
- HEX SHA-256（两次相同）：`3c9c268805dae7db0328cdf8cf6c4b7dd14efcb03da303aa662800832c4e3f40`。

三种产物在两次构建中均逐字节一致，并与仓库 `build/` 中对应历史产物一致。因此，可移植性修复改变的是配置行为，没有改变该固件镜像。

push 与拉取请求工作流又分别使用 CMake 3.31.6 和 ARM GNU Toolchain 13.2.1 重复构建（[运行 32363630202](https://github.com/Ai-Thinker-Open/ra11-ra20/actions/runs/32363630202)、[运行 32363644586](https://github.com/Ai-Thinker-Open/ra11-ra20/actions/runs/32363644586)）。两次 CI 均为同样的 2 行警告、0 错误，text/data/bss 为 45,740/524/7,688 字节，入口 `0x8005cf5`，ELF/BIN/HEX 哈希分别一致为 `f16edb6c3c294422ba9315550ad5997481c8adddab4216d022d9c8992bf7f63b`、`ead490c1e2fb5d813f5940c81ef635fcb526e2760f939a6acde8ea38ceff57d6`、`54c53d8a4d5f8f1b1bf7faa5627821334ee98b927e5da71fe9f308cc297e313f`。GCC 13 与 GCC 10 的输出不同属于预期；可复现结论只在已记录的相同工具链内成立。

LR11xx 驱动会刻意给出兼容提醒：新版 LoRa 同步字 API 要求射频固件不低于 0x303。验证保留该提醒；只有确认真实模组固件后，才应定义 `LR11XX_DISABLE_WARNINGS`。

本验证不声称完成烧录、启动、引脚、射频、距离、互通、功耗、压力或法规测试。
