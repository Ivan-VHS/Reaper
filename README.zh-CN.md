<!-- Reaper README · 简体中文 · project maintainer: Ivan-VHS -->
<!-- Reaper / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="Reaper editorial identity cover" width="100%" />
<h1>Reaper — Flow-First 流程优先编程语言</h1>
<p><strong>统一语义核心、类型化 FlowIR、可验证的降级过程与可预测执行。</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## 项目简介

Reaper 是面向 `.rpr` 源文件的流程优先编程语言与工具链。其核心设计是分阶段流水线：从源代码经过类型化中间表示与可验证降级，最终生成运行时产物。仓库还包含语言工具、原生组件、开发工作台和明确的集成契约。

## 核心能力

- 面向 `.rpr` 程序的词法分析器、解析器、语法配置与结构化运行时。
- 类型化 FlowIR，以及源代码 → 验证 → 降级 → 产物的分阶段流水线。
- Reaper 字节码 VM（仅覆盖已验证子集）；旧兼容宿主仅作为临时迁移路径。
- 静态诊断、REPL、JSON 输出、执行限制和可选哈希链审计记录。
- 显式导入、隔离作用域、缓存导出以及依赖循环诊断。
- 开发工具包括 Clo Reaper Studio、多文档 RPR 文件编辑器、NEKO 工具和 SPIT 框架工具。

## 编译与执行流程

``.rpr 源代码` → 词法/语法分析 → 类型化 FlowIR → 验证 → 可验证降级 → 虚拟机或目标产物`

## 技术栈

| Area | Details |
|---|---|
| 语言源文件 | `.rpr` |
| 运行时与工具 | Reaper（.rpr）；受限的原生 C17 后端 |
| 原生组件 | C17 / CMake |
| 开发工具 | CLI、REPL、Studio 与编辑器工具 |
| 集成模型 | 版本化契约与独立配置的适配器 |

## 快速开始

**启动 REPL**

```bash
reaper --version
reaper --repl
```

**仅检查源文件，不执行程序**

```bash
reaper --check path/to/program.rpr
```

**运行源文件**

```bash
reaper path/to/program.rpr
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

Reaper（`.rpr`）是规范语言和语义来源。原生 C17 后端目前仅覆盖经过验证的子集；完整兼容宿主和自举仍处于迁移阶段。Python 兼容层不是目标产品架构，只有在行为等价测试和无 Python CI 通过后才能移除。原生目标存在并不代表所有 `.rpr` 程序都已能编译为独立可执行文件。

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

## Reaper-first 架构

Reaper（`.rpr`）是应用逻辑、领域规则、流程编排、测试和第一方工具的规范语言。原生代码仅保留在 ABI、系统接口和受限运行时边界。迁移以行为等价和一致性测试为准；在等价性得到证明前，不删除旧实现。详见 [Reaper-first 架构](docs/REAPER_FIRST_ARCHITECTURE_V1.md)。

## 视觉识别与证据

封面是品牌编辑视觉，并非产品截图。原有的 `assets/screenshots/reaper-studio.png` 实际展示的是带有 runner 日志的 Windows 主机桌面，并非 Reaper Studio，因此不会将其用于产品展示。真实截图必须来自明确的构建版本，并记录对应提交、平台和采集环境。

---

> 以简驭繁，以法成形。
