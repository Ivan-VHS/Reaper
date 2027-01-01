# Reaper — Flow-First 编程语言与开发工具链

![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** 作品集采用统一的视觉外壳；每个产品自身的用途、技术边界、成熟度与身份仍是首要准则。

<p align="center"><img src="assets/ivan-vhs-brand.svg" alt="Ivan-VHS — Reaper" width="100%"></p>

**让执行过程显式化。为每种 effect 定义契约。在信任 backend 之前先验证语义。**

[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

Reaper 是一门编程语言及其工具链，用结构化的 `.rpr` 源码表达程序意图。编辑器、前端、运行时、命令行工具和集成接口是同一契约驱动系统中的独立阶段。项目强调清晰的工作流、明确的能力边界，以及保留上下文的诊断信息。

## 语言与工具链能力

- **语言前端：** 解析和检查 Reaper 源码，提供类型化结构，并在已定义范围内保留稳定的 `RPR-E####` 诊断编号。
- **CLI 与 Studio：** 通过命令行和桌面环境检查与使用语言功能。
- **RPR File Editor：** 多文档 `.rpr` 编辑、语法高亮、统一诊断、安全保存和格式化。打开或保存文件不会隐式执行源码。
- **NEKO v2：** 通过 Reaper API 和 `reaper-neko` CLI 对无损索引容器进行打包、验证、检查和解包。
- **Hyter：** 将受限的框架描述编译为确定性、摘要绑定的计划，并保留显式晋级/回滚快照；它不宣称通用跨语言源码融合。
- **.SPIT：** 使用 C# 14 / .NET 10 工具检查 .NET 工作区、追踪项目依赖、发现 NuGet 版本漂移并生成确定性的演进计划。
- **ImageForge：** 可选的本地图片生成服务，需要单独安装；项目不附带模型权重或兼容推理后端。

## 快速开始

依赖项取决于具体工作流。语言包使用 Python；可选服务和集成有各自的前置条件。

```sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper --help
```

可选组件需要单独安装和配置。源码检查通过并不代表所有运行时、原生编译器或外部 provider 均已安装。

## 当前成熟度与边界

当前项目包含可用的语言前端、诊断、CLI、Studio 和安全 RPR 编辑工作流。编译器与运行时一致性、更广泛的 conformance 覆盖、原生工具链成熟度和自举能力仍是独立的发展目标。Reaper 不宣称无依赖原生编译器或完全自举式启动。

只有在安装兼容的本地后端和模型后，ImageForge 才能运行。Hyter 生成的计划和 .SPIT 生成的报告都是供审查的数据，不会悄悄执行项目代码或改写工作区。

## 文档与导航

- [语言概览](LANGUAGE.md)
- [系统架构](ARCHITECTURE.md)
- [快速入门](GETTING_STARTED.md)
- [可视化帮助索引](VISUAL_HELP_ATLAS.md)
- [NEKO v2 规范](docs/NEKO_V2.md)
- [Hyter 与 .SPIT 规范](docs/)
- [发布版本](https://github.com/Ivan-VHS/Reaper/releases)
- [参与贡献](CONTRIBUTING.md) · [安全政策](SECURITY.md) · [许可证](LICENSE)

## 搜索关键词

Reaper 编程语言 · Flow-First 语言 · `.rpr` 源码编辑器 · 编程语言诊断 · Python 语言工具 · CLI 与桌面 IDE · 确定性框架规划 · NEKO 二进制容器 · .NET 依赖分析
