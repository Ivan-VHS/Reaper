# Reaper：面向流程的编程语言

<!-- README_LANGUAGE_SWITCHER -->
**语言：** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> 项目总览：[Ivan-VHS 项目组合索引](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

![Reaper Studio 桌面应用界面截图](assets/screenshots/reaper-studio.png)

> Reaper Studio 界面预览；桌面发行包是否可用以 GitHub Releases 为准。

**IVAN-VHS / IMPERIAL NOIR & GLASS.** 本项目属于采用统一视觉外壳的工程作品集；Reaper 语言自身的身份、技术边界与实际成熟度仍为首要准则。[作品集品牌规范](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md)。

- 为 .rpr 源文件提供词法分析器、语法分析器、语法配置和结构化运行时。
- 通过命令行提供静态分析与诊断。
- 显式模块导入、隔离作用域、缓存导出以及依赖循环诊断。
- 支持 Canonical IR 和可选的 Python 字节码 VM；树遍历解释器仍作为兼容执行路径保留。
- 提供 REPL、JSON 输出、执行限制和可选的哈希链审计日志。
- 为编辑器、框架和本地开发工作台提供工具与集成。

## 实现状态

Python 参考运行时是当前主要的可执行语言实现。原生 C17 库和集成正在同步开发，但这并不代表所有语言功能都已具备完整的原生编译器一致性、自举能力或原生 AOT 编译支持。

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

Makefile 还提供：

~~~sh
make build
make test
~~~

## CLI 选项

| 命令或选项 | 用途 |
|---|---|
| python -m reaper FILE.rpr | 使用 reference runtime 执行 |
| --check / --lint | 解析与静态分析，不执行源码 |
| --syntax-only | 仅 lexer 和 parser 检查 |
| --engine treewalk / --engine vm | 选择参考执行引擎 |
| --json | 输出结构化结果和诊断 |
| --profile | 输出耗时和解释器步骤 |
| --steps N、--items N、--text-length N | 设置 reference runtime 资源上限 |
| --emit-c PATH | 输出受支持的 C17 子集 |
| --native PATH | 编译受支持的 native 子集 |
| --capsule-root PATH | 启用本地 Capsule 快照 |

完整选项请运行 python -m reaper --help。Native FFI 必须通过 --allow-native-ffi 显式启用，并且只应加载可信库。

## 架构与文档

- [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md)
- [功能矩阵](docs/FEATURES.md)
- [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md)
- [架构](docs/ARCHITECTURE.md)
- [Conformance corpus](conformance/README.md)
- [KA 源代码配置](docs/KA_UKRAINIAN_CODING_PROFILE_V1.md)
- [Reaper Studio 指南](docs/REAPER_IDE.md)
- [文档索引](docs/README.md)
- [贡献指南](CONTRIBUTING.md) · [安全策略](SECURITY.md)

修改语言时请维护语法、语义、IR、runtime 和 backend 契约。许可证：[Apache-2.0](LICENSE)。

## 新手资源

- [入门指南](GETTING_STARTED.zh-CN.md)
- [常见问题](FAQ.zh-CN.md)

## 仓库工程完整性
项目 0→100 验收地图见[工程完整性配置](docs/REPOSITORY_ENGINEERING_COMPLETENESS_V1.md)。路径与工作流机器契约见[repository-completeness.v1.json](repository-completeness.v1.json)。运行 `python tools/verify_repository_completeness.py` 进行检查。

## Reaper Studio、桌面构建与安装器

Reaper Studio 是面向 `.rpr` 和 `.ka` 的 Tk 桌面 IDE。桌面构建 workflow 已配置为在版本标签（`v*`）上生成独立 ZIP 和通用 Python runtime wheel。

[GitHub Releases](https://github.com/Ivan-VHS/Reaper/releases) 当前只列出 `preview-2026-12-04`，没有附加二进制资产，因此桌面 ZIP 和 wheel 暂不可下载。可先从源码安装 Python 参考 runtime：

```sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
reaper-studio
```

### IVHS-Installer

IVHS-Installer 是 Ivan-VHS 桌面应用共用的包安装器。它识别主机系统和架构，从各应用仓库解析兼容资产，并在可用时验证发布者 SHA-256。它将便携包安装到当前用户目录，不会把 Windows-only 包提供给 Linux 或 macOS。

Reaper 的目录包括 Reaper Studio、Pytyliki Workbench、OPlague Workbench、VentuSample、DAK Native Desktop、Kaskad Workbench、Ynifed Workbench 和 MEMENTO Desktop。真正可安装的版本取决于各项目 Releases 中已发布的资产。参见 [IVHS-Installer v1](docs/IVHS_INSTALLER_V1.md)。

## 神经学习与 AutoTeacher

Reaper 包含离线 CPU 神经学习引擎，支持八种模型族：Balam、Chinch Sopio-M、JJUUy、Bell AMI、U men YART、Soni Spros、Pbravanchio 和 EVANJELLY。引擎提供本地自动微分、小批量训练、Adam/SGD 优化器和 JSON checkpoint，不依赖外部 AI 服务。

```sh
reaper-neural catalog
reaper-neural self-test
reaper-neural-teacher train --data dataset.json --model all --task regression --checkpoint-dir models/learned
reaper-neural-teacher self-test
```

`reaper.neural_teacher.AutoTeacher` 负责数据集预检、学习模式选择、确定性验证划分、有界训练计划、early stopping 和可选 JSON checkpoint。训练仅使用本地明确提供的数据。参见 [Neural Frameworks v1](docs/NEURAL_FRAMEWORKS_V1.md) 和 [Neural AutoTeacher v1](docs/NEURAL_AUTO_TEACHER_V1.md)。

## HYR / HopeYouRise 独立游戏引擎

HYR 位于 `hyr/`，是可独立构建的 C17 2D runtime。Reaper 使用单独测试的 combat 和 sprite-presentation policy libraries 组合该引擎；游戏规则保留在 Reaper contracts 中，不被硬编码进操作系统。

独立构建和测试：

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

DAK 通过用户空间 host boundary 提供输入、会话权限和 surface presentation。HYR 不是内核模块。参见 [HYR Engine v1](docs/HYR_ENGINE_V1.md) 和 [HYR ecosystem adapters v1](docs/HYR_ECOSYSTEM_ADAPTERS_V1.md)。

## 多文件项目检查与资源限制

多文件项目检查命令：

```sh
python -m reaper project check reaper.project.json
```

它对多文件 import closure 和 effect policy 执行非执行式静态检查。Reference runtime 可通过 `--steps N`、`--items N` 和 `--text-length N` 限制执行资源。Native FFI 必须通过 `--allow-native-ffi` 显式启用；只应加载可信库。

## 发布流程、质量标准与贡献

- [Reaper 2027 Language Quality Standard](docs/REAPER_2027_LANGUAGE_STANDARD.md)：300 项质量指标和六个验收门槛。
- [Release lifecycle specification](release/SPEC.md)：Alpha/Beta/RC/GA/LTS 门槛、SemVer、可复现产物和事件分流。
- [Release controller policy](release/release_lifecycle.rpr) 与 [policy tests](release/release_lifecycle_tests.rpr)。
- [Migration policy](release/MIGRATION.md) 和 [known issues/evidence ledger](release/KNOWN_ISSUES.md)。
- [Product Core Audit](product-core/PRODUCT_CORE_AUDIT_V1.json)：已选主应用模块、观测到的实现状态和产品化门槛。
- [Unified documentation standard](docs/UNIFIED_DOCUMENTATION_STANDARD.md) 与 [documentation control](docs/DOCUMENTATION_CONTROL.md)。

共享视觉系统遵循 [IVHS Unified Visual System 2027](design-system/IVHS_UNIFIED_DESIGN_SYSTEM_2027.md)。颜色清单见 [IVHS Triad 22](docs/IVHS_COLOR_SYSTEM_V1.md)；CSS 2027 文件仍是 dark-mode prototype，不能视为完整生产主题。

项目分发采用 [Apache-2.0](LICENSE)。变更必须保留语法、语义、IR、runtime、ABI 和 backend 之间的明确契约。
