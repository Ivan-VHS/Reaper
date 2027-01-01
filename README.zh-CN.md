<!-- Reaper README · 简体中文 · top-tier repository identity v1 -->
<div align="center">
<img src="assets/reaper-hero.svg" alt="Reaper language and toolchain hero artwork" width="100%" />
<img src="assets/reaper-architecture.svg" alt="Reaper source-to-runtime architecture diagram" width="49%" />
<img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio desktop screenshot" width="49%" />

# Reaper — Flow-First 流程优先编程语言

**统一语义核心、类型化 FlowIR、可验证降级与可预测执行。**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Language-.rpr-171717?style=for-the-badge" alt="Reaper .rpr language" />
<img src="https://img.shields.io/badge/IR-Typed%20FlowIR-d4af37?style=for-the-badge" alt="Typed FlowIR" />
<img src="https://img.shields.io/badge/Tools-CLI%20%7C%20Studio-171717?style=for-the-badge" alt="CLI and Studio" />
</div>

## 项目概览

Reaper 是面向 `.rpr` 源码的流程优先编程语言与工具链。其流水线将源文本转换为类型化中间表示，执行验证，并受控地降级为运行时或目标产物。仓库还包含语言工具、开发工作台、集成适配器与一致性契约。

## 核心能力

- 面向 `.rpr` 程序的词法分析器、解析器、语法配置与结构化运行时。
- 类型化 FlowIR，以及分阶段的源码 → 验证 → 降级 → 产物流水线。
- 以 `.rpr` 编写的 Reaper 字节码执行与语义模型；原生 C17 后端仅执行文档所述受限子集。
- 静态诊断、REPL、JSON 输出、执行限制与可选哈希链审计记录。
- 支持显式导入、隔离作用域、缓存导出与依赖环诊断的模块系统。
- CLI、Clo Reaper Studio、多文档 RPR 编辑器、NEKO 工具和 SPIT 框架工具。

## 编译与执行模型

```text
`.rpr` 源码 → 词法与语法分析 → 类型化 FlowIR → 验证 → 可验证降级 → VM 或目标产物。
```

## 快速开始

`.rpr` 工作流需要 Reaper CLI/runtime。原生后端需要 CMake 与支持 C17 的编译器。可选桌面工具和集成有各自的宿主要求。

启动 REPL，并在不执行源码的情况下检查程序：

```bash
reaper --version
reaper --repl
reaper --check path/to/program.rpr
reaper path/to/program.rpr
```

## 原生后端

可选原生目标：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## 工程边界

当前原生 C17 后端仅支持文档明确的已验证子集。通用兼容宿主与自举流程仍处于过渡阶段；只有通过无 Python 验收门禁并提供行为一致性证据后，才能宣称具备原生或自举能力。CMake 构建原生目标并不意味着每个 `.rpr` 程序都已成为独立原生可执行文件。

## 架构职责

Reaper `.rpr` 是语言语义、应用策略、工作流、验证、测试和第一方开发工具的规范来源。原生组件仅保留在已验证的平台、ABI、硬件、图形、媒体或实时处理边界。

## 文档

- [语言指南](LANGUAGE.md)
- [快速入门](GETTING_STARTED.md)
- [架构](ARCHITECTURE.md)
- [Flow-First 流水线契约](PRODUCT_CORE_V1.md)
- [交互式模块图谱](PROJECT_ATLAS.md)
- [SPIT 框架](docs/SPIT_V1.md)
- [ImageForge 本地工作流](docs/IMAGEFORGE_V1.md)
- [Reaper 生态迁移](docs/REAPER_ECOSYSTEM_MIGRATION_V1.md)
- [许可与协作](LICENSING_AND_COLLABORATION.md)
- [发行历史](https://github.com/Ivan-VHS/Reaper/releases)

## 验证

Run source checks with `reaper --check`. Native targets use CMake where enabled; conformance expectations are defined by project contracts and tests.

## 参与贡献与许可

Contributions should follow [CONTRIBUTING.md](CONTRIBUTING.md). Licensing terms are in [LICENSING_AND_COLLABORATION.md](LICENSING_AND_COLLABORATION.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). Status claims are limited to the verified implementation boundaries described above.</sub>
