# Reaper

<!-- README_LANGUAGE_SWITCHER -->
**语言：** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> 项目总览：[Ivan-VHS 项目组合索引](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

![Reaper Studio 桌面应用界面截图](assets/screenshots/reaper-studio.png)

> Reaper Studio 界面预览；桌面发行包是否可用以 GitHub Releases 为准。

**IVAN-VHS / IMPERIAL NOIR & GLASS.** 本项目属于采用统一视觉外壳的工程作品集；Reaper 语言自身的身份、技术边界与实际成熟度仍为首要准则。[作品集品牌规范](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md)。

**具有数据流组合、语义核心和多层工具链的编程语言。**

Reaper 用于表达有序数据转换、类型化契约和显式副作用边界。主要源文件扩展名为 .rpr。乌克兰语 KA 源代码配置使用 .ka，并共享相同的规范语义。

[![CI](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml)
[![Desktop build](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml)
[![CodeQL](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml)

## 语言模型

- **数据流组合：** :: 运算符明确表达转换顺序。
- **契约：** 支持的语法可表达前置条件、后置条件和状态不变量。
- **副作用：** I/O、状态变更和特权操作具有明确边界。
- **诊断：** 稳定诊断代码与源码位置供 CLI 和编辑器工具使用。
- **执行：** Python reference runtime 是当前受支持语言子集的行为参考。
- **KA 配置：** 乌克兰语关键字和 Unicode 标识符映射到规范语义。

示例：

~~~rpr
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4, 5]
make doubled := values :: map(double)
emit doubled
~~~

某项语法能否执行取决于具体 backend。在一个工具中能够解析，并不意味着其他 backend 已实现该功能。

## 实现状态

| 部分 | 当前用途 | 成熟度边界 |
|---|---|---|
| Lexer、parser 和语义检查 | 受支持语言子集的 frontend | 以语义测试和 conformance corpus 为准 |
| Python runtime | 参考执行语义 | 主要行为基准 |
| CLI 和 REPL | 检查、运行和报告 | Python package entry points |
| Reaper Studio | 用于 .rpr 和 .ka 的 Tk 桌面 IDE | IDE 可用不代表 backend 功能等价 |
| LSP 和 DAP | 编辑器协议服务 | 各项能力单独跟踪 |
| Native C17 compiler | 已检查 IR 和有限 lowering | 部分实现，不代表完整语言、ABI 或 runtime 等价 |
| VOLT//15 backend | 受 intrinsic 限制的 native 子集 | 不是通用 native backend |

Native 构建成功仅证明该次构建和测试覆盖的目标与用例，不代表完整 .rpr 兼容性或与 Python reference runtime 等价。

## 要求与安装

- Python 3.10+：包和 reference runtime。
- CMake 3.16+ 与 C17 编译器：native targets。
- Git。

在仓库根目录安装：

~~~sh
python -m pip install -e .
~~~

只检查源码，不执行：

~~~sh
python -m reaper --check examples/flow.rpr
~~~

通过 reference runtime 运行：

~~~sh
python -m reaper examples/flow.rpr
~~~

启动 Reaper Studio：

~~~sh
reaper-studio
~~~

也可以从当前 checkout 启动：

~~~sh
python reaper_desktop.py
~~~

## 仓库验证

~~~sh
make verify-all
~~~

仓库级验证入口为 [scripts/verify-all.sh](scripts/verify-all.sh)。当前 commit 实际执行的检查以脚本输出和 CI workflow 为准。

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
