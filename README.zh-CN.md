# Reaper

<p align="center"><strong>通用系统编程语言与开发工具链。</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

<p align="center"><img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio 桌面预览" width="100%"></p>

## 项目简介

Reaper 是面向可读系统代码和应用代码的编程语言及工具链项目。仓库包含语言前端、参考运行时、编译器与工具链开发、诊断系统、测试以及 Reaper Studio。

## 主要功能

- 明确的语言语法和类型化程序结构。
- 用于语言行为的诊断机制与一致性测试。
- 命令行工作流和桌面 Studio 环境。
- Ivan-VHS 项目体系内的共享契约与集成。
- **Reaper Vision：**基于 C#/.NET 10 的 GUI 与媒体运行时，包含 Avalonia 播放器和连接现有 Reaper C17 ABI 的 NativeAOT 适配器；[集成指南](integrations/reaper-vision/README.md)。

## 快速开始

安装源码包并检查示例：

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
~~~

## 当前状态

编译器、运行时、自举能力和桌面安装包分别跟踪成熟度。请先查看功能文档和 Releases，不要据此假定某项能力或二进制包已经可用。

**了解更多：**[语言概览](LANGUAGE.md) · [架构](ARCHITECTURE.md) · [入门指南](GETTING_STARTED.md) · [发布版本](https://github.com/Ivan-VHS/Reaper/releases) · [许可证](LICENSE)
