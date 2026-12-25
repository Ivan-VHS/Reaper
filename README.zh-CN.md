# Reaper

<!-- README_LANGUAGE_SWITCHER -->
**语言：** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> 项目总览：[Ivan-VHS 项目组合索引](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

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
