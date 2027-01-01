<!-- Reaper README · 简体中文 · project maintainer: Ivan-VHS -->
<div align="center">
<img src="assets/reaper-hero.svg" alt="Reaper 语言与工具链主视觉" width="100%" />
<img src="assets/reaper-architecture.svg" alt="Reaper 从源代码到运行时的架构图" width="32%" />
<img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio 桌面界面截图" width="32%" />

# Reaper — Flow-First 流程优先编程语言

**统一语义核心、类型化 FlowIR、可验证的降级过程与可预测执行。**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Language-.rpr-161616?style=for-the-badge" alt="Reaper .rpr language" />
<img src="https://img.shields.io/badge/Pipeline-typed_FlowIR-f0c94a?style=for-the-badge" alt="Typed FlowIR" />
<img src="https://img.shields.io/badge/Tooling-CLI%20%7C%20Studio-161616?style=for-the-badge" alt="CLI and Studio tooling" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>

## 项目简介

Reaper 是面向 `.rpr` 源文件的流程优先编程语言与工具链。其核心设计是分阶段流水线：从源代码经过类型化中间表示与可验证降级，最终生成运行时产物。仓库还包含语言工具、原生组件、开发工作台和明确的集成契约。

## 核心能力

- 面向 `.rpr` 程序的词法分析器、解析器、语法配置与结构化运行时。
- 类型化 FlowIR，以及源代码 → 验证 → 降级 → 产物的分阶段流水线。
- 可选 Python 字节码虚拟机；保留树遍历解释器作为兼容执行路径。
- 静态诊断、REPL、JSON 输出、执行限制和可选哈希链审计记录。
- 显式导入、隔离作用域、缓存导出以及依赖循环诊断。
- 开发工具包括 Clo Reaper Studio、多文档 RPR 文件编辑器、NEKO 工具和 SPIT 框架工具。

## 编译与执行流程

``.rpr 源代码` → 词法/语法分析 → 类型化 FlowIR → 验证 → 可验证降级 → 虚拟机或目标产物`

## 技术栈

| Area | Details |
|---|---|
| 语言源文件 | `.rpr` |
| 运行时与工具 | Python |
| 原生组件 | C17 / CMake |
| 开发工具 | CLI、REPL、Studio 与编辑器工具 |
| 集成模型 | 版本化契约与独立配置的适配器 |

## 快速开始

**启动 REPL**

```bash
python -m reaper --version
python -m reaper --repl
```

**仅检查源文件，不执行程序**

```bash
python -m reaper --check path/to/program.rpr
```

**运行源文件**

```bash
python -m reaper path/to/program.rpr
```

Optional native targets:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## 项目导航

- [Language runtime and tooling](reaper/)
- [Applications and developer workbenches](applications/)
- [Integrations and adapters](integrations/)
- [Tests and conformance checks](tests/)
- [Native source and build configuration](CMakeLists.txt)

## 工程边界

当前默认虚拟机使用 Python 字节码运行时，树遍历路径作为兼容方案保留。CMake 可构建仓库中的原生目标，但原生组件的存在并不意味着所有 `.rpr` 程序都已能编译为独立原生可执行文件。特定提供方适配器仍是独立且需要显式配置的集成。

## 文档

- [语言指南](LANGUAGE.md)
- [快速开始](GETTING_STARTED.md)
- [架构](ARCHITECTURE.md)
- [Flow-First 流水线契约](PRODUCT_CORE_V1.md)
- [交互式模块图谱](PROJECT_ATLAS.md)
- [SPIT 框架](docs/SPIT_V1.md)
- [ImageForge 本地工作流](docs/IMAGEFORGE_V1.md)

- [Licensing and collaboration](LICENSING_AND_COLLABORATION.md)
- [Release history](https://github.com/Ivan-VHS/Reaper/releases)

## 项目维护者

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [许可证](LICENSE)
