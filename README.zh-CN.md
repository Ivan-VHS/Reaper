# Clo Reaper：Reaper 编程语言平台

<p align="center"><strong>CLO REAPER / 语言核心 / 工具链 / STUDIO</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · CLO REAPER</sub></p>

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

Clo Reaper 是围绕 Reaper 编程语言构建的集成平台：编辑器、编译器、运行时和集成共同组成一套契约驱动的工具链。

- 为 .rpr 源文件提供词法分析器、语法分析器、语法配置和结构化运行时。
- 通过命令行提供静态分析与诊断。
- 显式模块导入、隔离作用域、缓存导出以及依赖循环诊断。
- 支持 Canonical IR 和可选的 Python 字节码 VM；树遍历解释器仍作为兼容执行路径保留。
- 提供 REPL、JSON 输出、执行限制和可选的哈希链审计日志。
- 为编辑器、框架和本地开发工作台提供工具与集成。

## 实现状态

- **.SPIT：** 统一的 C# 14 / .NET 10 程序集，核心功能为 **Project Compass & Impact Radar**。它静态绘制 .NET 工作区的项目/包依赖图，追踪直接与传递影响范围，发现 NuGet 版本漂移、缺失的项目引用和依赖环，并生成绑定工作区摘要的审查计划。提供 `spit doctor`、`spit impact` 和 `spit plan` 命令。分析为只读操作：不会执行项目代码，也不会修改文件。[规范](docs/SPIT_V1.md)。
- **NuGet 分发：** 已准备 `Reaper.SPIT`（C# 库）和 `Reaper.SPIT.Tool`（全局 `spit` 命令）两个包。公开发布还需要经过审查的版本、可用的包 ID，以及 GitHub Actions 中的 `NUGET_API_KEY` 密钥。[发布说明](docs/SPIT_NUGET.md)。

## 3. 🩸 血契规范

## 快速开始

需要 Python 3.10 或更高版本。请在仓库根目录执行：

~~~bash
python -m reaper --version
python -m reaper --repl
~~~

在不执行程序的情况下检查源文件：

~~~bash
python -m reaper --check path/to/program.rpr
~~~

运行 Reaper 程序：

~~~bash
python -m reaper path/to/program.rpr
~~~

## 原生组件

仓库还包含 C17 组件和 CMake 配置。可使用支持 C17 的工具链构建原生目标：

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
~~~

## 平台

参考运行时面向 Windows、Linux 和 macOS。当前桌面工作台主要面向 Windows。

## 文档

- [语言指南](LANGUAGE.md)
- [快速入门](GETTING_STARTED.md)
- [项目契约](docs/UNIFIED_PROJECT_CONTRACT.md)
- [示例](examples/README.md)

## 参与和许可证

请参阅 [CONTRIBUTING.md](CONTRIBUTING.md)、[SECURITY.md](SECURITY.md) 和 [LICENSE](LICENSE)。
