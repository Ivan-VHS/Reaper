# Reaper — 面向流的系统语言

<p align="center"><img src="assets/ivan-vhs-brand.svg" alt="Ivan=VHS — Reaper" width="100%"></p>

**让执行过程显式化。为每种 effect 定义契约。在信任 backend 之前先验证语义。**

Reaper 是一种面向流的系统语言，拥有自己的源代码语法（`.rpr`）、语言语义、诊断系统和开发工具。它围绕类型化操作、显式 effect、不变量和可检查执行来设计，而不是把宿主语言脚本包装成一门新语言。

语言定义由 Semantic Core 和 conformance 测试语料确定。编译器原型、参考工具和编辑器界面都只是实现路径；任何单一实现都不能独立定义这门语言。

[构建与验证](#构建与验证) · [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) · [语言功能](docs/FEATURES.md) · [Conformance 测试语料](conformance/README.md) · [架构](docs/ARCHITECTURE.md) · [Studio / IDE](docs/REAPER_IDE.md) · [文档索引](docs/README.md)

## 语言契约

Reaper 将程序视为一个类型化流程，其操作、状态转换和 effect 都可以检查和验证。核心设计包括：

- **流式组合。** Pipeline 明确表达数据流动与阶段顺序。
- **类型化语义。** Semantic Core 独立于具体实现定义受支持的源代码形式及其含义。
- **契约与不变量。** 前置条件、后置条件和不变量检查属于程序行为，而不是非正式注释。
- **显式 effect 与边界。** 状态、I/O 和特权操作都需要明确的所有权和声明式契约。
- **源码定位诊断。** 错误保留源码位置和结构化诊断标识。
- **先做 conformance，再声明 parity。** Backend 只对测试语料实际覆盖的行为具备兼容性。

## 工具链与当前成熟度

| 层面 | 当前状态 | 边界 |
|---|---|---|
| 源语言、lexer/parser、语义契约和诊断 | **IMPLEMENTED** | 规范支持范围由 Semantic Core 和 conformance 数据定义 |
| CLI、REPL、Windows Studio 基础、LSP 和 DAP | **PARTIAL / AVAILABLE** | 开发工具已存在；功能覆盖单独跟踪 |
| 原生 C17 编译器/runtime 路径 | **PARTIAL** | 有界组件与原型；尚未达到功能等价或完整 parity 验证 |
| Bytecode VM 与类型化 IR 流程 | **IN PROGRESS** | 只有已文档化且通过验证的阶段才构成可执行保证 |
| 特权硬件服务和目标平台 backend | **NOT COMPLETE** | 原型、manifest 或策略声明不等于硬件执行证据 |
| Jora 应用脚手架与产品目录 | **PARTIAL / SPECIFICATION** | 脚手架和目录不意味着编辑器已完整可安装 |

仓库中保留了用于兼容和 bootstrap 的 legacy/reference 执行路径。它不是规范语言定义，也不是生产 runtime 的权威来源。生产语义由 Reaper 自身规范和 conformance 证据决定；原生实现必须通过测试证明 parity。

## 构建与验证

使用仓库提供的统一验证入口：

```sh
make verify-all
```

该命令运行配置的 reference/compatibility 检查和原生 CTest 测试。验证语言契约时，请从 [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) 和相关 [conformance 测试语料](conformance/README.md) 开始。测试通过只证明被测试的行为，不代表未测试的 backend 或特权 effect 已获得认证。

## Reaper Studio 与开发者界面

仓库包含 Reaper Studio 的实际界面截图。终端与 toolchain 图示仅作为补充预览，并不表示所有编译阶段或 backend 均已完成。

![Reaper Studio UI 截图](assets/screenshots/reaper-studio.png)

![Reaper 终端预览](assets/reaper-terminal-preview.svg)

![Reaper toolchain 预览](assets/reaper-toolchain-preview.svg)

## 架构导航

| 主题 | 规范入口 |
|---|---|
| 源语法、类型和语义 | [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md) |
| 支持的功能与限制 | [功能矩阵](docs/FEATURES.md) |
| 测试用例与预期行为 | [Conformance 测试语料](conformance/README.md) |
| 编译器/runtime 阶段职责 | [架构](docs/ARCHITECTURE.md) |
| 执行证据与阶段追踪 | [Execution Trace v1](docs/REAPER_EXECUTION_TRACE_V1.md) |
| Windows 开发环境 | [Studio / IDE](docs/REAPER_IDE.md) |
| 架构决策 | [ADR](docs/adr/README.md) |

## 工程边界

- Reaper 语义不由 Python、C17 或 JavaScript 参考实现定义。
- 原生 backend 仅支持经过验证的子集；没有 conformance 证据时不得宣称完整语言 parity。
- DABI64、处理器服务和硬件操作需要独立的版本化契约、实现及目标平台验证。
- 提案、manifest、目录和路线图描述预期结构，不构成功能已交付的证明。

修改语法、语义、IR、runtime 或 backend 前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。安全漏洞请通过 [SECURITY.md](SECURITY.md) 报告。Reaper 采用 [Apache-2.0 License](LICENSE)。

**显式语义。可检查执行。版本化契约。没有证据，不作声明。**
