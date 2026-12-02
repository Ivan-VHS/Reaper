# Reaper
### 一门轻量、以数据流组合为核心的编程语言

<p align="center"><img src="assets/brand/hero.svg" alt="Reaper 编程语言" width="100%"></p>
<p align="center"><strong>清晰表达 · 组合数据流 · 显式管理副作用</strong><br><img src="https://img.shields.io/badge/version-0.1.0-7C3AED?style=for-the-badge" alt="版本"> <img src="https://img.shields.io/badge/Python-3.10%2B-2563EB?style=for-the-badge" alt="Python"> <img src="https://img.shields.io/badge/runtime-zero%20third--party%20deps-0F766E?style=for-the-badge" alt="运行时"> <img src="https://img.shields.io/badge/license-Apache--2.0-111827?style=for-the-badge" alt="许可证"></p>

**Reaper 是一门独立的、以数据流为先的编程语言。** 它让状态修改显式可见，并允许值通过可组合的转换步骤传递。0.1 版本是可执行的首个里程碑，包含词法分析器、语法分析器、树遍历解释器、CLI、示例、文档和测试。

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## 让数据流在代码中清晰可见

**0.1.0** 包含 Python 3.10+ 树遍历解释器，以及可生成带源码位置的可移植 IR 的静态编译前端。编译器和实验性宿主 API 均仅使用 Python 标准库。

<p align="center"><img src="assets/brand/flow.svg" alt="Reaper 数据流组合图" width="100%"></p>

```reaper
craft double(value) {
    yield value * 2
}

make numbers := [1, 2, 3, 4]
make answer := numbers ~> map(double) ~> sum()
emit "answer = " ++ text(answer)
```

## 运行 Reaper

## 0.1 已实现的功能

| 语言能力 | 当前实现 |
|---|---|
| **清晰的源代码** | Unicode 标识符、注释和转义文本字面量 |
| **函数** | `craft`、词法闭包、递归和 `yield` |
| **显式状态** | 不可变的 `make`；通过 `vary` 与显式 `change` 管理可变状态 |
| **控制流** | `when / otherwise`、`each` 和 `loop while` |
| **数据流** | `~>` 组合，以及 `map`、`keep`、`fold` 等内置操作 |
| **诊断** | 保留源代码位置的词法、语法和运行时错误 |
| **执行限制** | 步骤预算、调用深度、集合元素数量和文本长度限制 |
| **静态编译前端** | 保守类型诊断、源码映射 IR、确定性摘要和常量折叠 |
| **宿主运行时基础** | 有界内存区域、actor/通道、可撤销能力、快照、性能分析和有限 C ABI 互操作 |
| **开发工具** | CLI、仅检查模式、`reaperc`、示例和标准库测试 |

## 运行仓库内的示例

<p align="center"><img src="assets/reaper-terminal-preview.svg" alt="Reaper hello 示例与语法检查的终端示意预览" width="100%"></p>

<sub>终端示意预览。图中内容对应仓库示例和 CLI 检查模式的预期输出；这不是从实际终端截取的屏幕截图。</sub>

### 环境要求

- Python 3.10 或更新版本
- 无需第三方运行时依赖

### 从仓库运行

```bash
git clone https://github.com/Ivan-VHS/Reaper.git
cd Reaper
python -m reaper examples/hello.rpr
python -m reaper examples/flow.rpr
python -m reaper --check examples/flow.rpr
reaperc examples/flow.rpr --optimize
python -m examples.reaper_architecture
```

本地安装命令：

```bash
python -m pip install -e .
reaper examples/hello.rpr
```

<p align="center"><img src="assets/brand/terminal-preview.svg" alt="Reaper 终端效果示意图" width="100%"></p>
<sub>根据仓库示例制作的展示图，并非真实应用运行截图。</sub>

## 0.1 版本功能

- 带源码位置的词法分析器，支持 Unicode 标识符、注释和转义字符串。
- 递归下降语句解析器与 Pratt 表达式解析器。
- 不可变的 `make` 绑定；通过 `vary` 和 `change` 显式修改。
- 函数、词法闭包、递归和 `yield`。
- 列表、索引、算术、比较、布尔值及严格文本拼接。
- `when / otherwise`、`each` 和 `loop while`。
- 使用 `~>` 组合数据流，并提供 `map`、`keep`、`fold`、`sum` 等内置操作。
- 通过 `emit`、`say` 和 `ask` 显式执行控制台 I/O。
- 源码定位诊断与受限执行。
- 基于标准库的测试，以及面向 Python 3.10–3.12 的 GitHub Actions CI。

## 解释器架构

<p align="center"><img src="assets/reaper-nine-systems.svg" alt="Reaper — nine runtime systems and trust boundaries" width="100%"></p>

Reaper 增加了九个可选的宿主架构方向：本地路由、纪元内存、作用域能力、性能分析、语义 IR、C ABI 互操作、状态快照、协作式 actor 和健康监控。这些是有边界的 API，并不意味着网络零拷贝、硬实时 GC、原生 JIT 或活动进程冻结已经实现。

源代码经过词法分析生成 token，再由语法分析器生成 AST，最后交给受限的树遍历解释器执行。控制台交互必须通过 `emit`、`say` 和 `ask` 等语言操作显式表达。普通表达式不会隐式获得文件系统、网络、时钟、进程、shell 或硬件访问能力。

| 层 | 职责 |
|---|---|
| CLI | 参数解析、UTF-8 源码加载与仅检查模式 |
| 词法分析器 | 带源码位置的确定性 token |
| 语法分析器 | 递归下降语句解析与 Pratt 表达式解析 |
| Runtime | 词法环境、函数、内置操作与数据流组合 |
| 诊断 | 源码错误中的文件、行和列信息 |
| 测试与示例 | 可运行示例和语义回归测试 |
| 打包 | Python 包与 CLI 入口；无第三方运行时依赖 |

## 资源限制

默认限制：1,000,000 个执行步骤、256 层嵌套函数调用、100,000 个集合元素，以及文本拼接生成的 1,000,000 个字符。可通过 `--steps`、`--items` 和 `--text-length` 配置。

这些限制用于控制资源消耗，**并不是安全沙箱**。不要假设 Reaper 能将不可信程序与宿主进程隔离。

- [语言参考](LANGUAGE.md) — 语法、表达式、内置操作和运行时限制。
- [架构](docs/ARCHITECTURE.md) — 实现层次与项目边界。
- [九大系统架构](docs/REAPER_SYSTEMS.md) — 九个运行时子系统、实现证据、边界与验收标准。
- [架构要求](docs/ARCHITECTURE_66.md) — 可验证的模块化和安全要求。
- [AETHER-ANAS 路线图](docs/AETHER_ANAS_ROADMAP.md) — 分阶段集成计划与验收门槛。
- [20 项系统工程计划](docs/20_SYSTEM_ENHANCEMENTS.md) — 工程契约与验收重点。
- [宪章配置](docs/CONSTITUTION_666_PROFILE.md) — 项目规则与符合性状态。
- [可运行示例](examples/) 和 [测试](tests/)。

20 项工程方向是**工程契约与规划工作**，并不代表 20 个运行时子系统已经全部实现。静态检查器和可移植 IR 前端已经实现；原生编译/JIT、语言级效果类型、GPU、分布式调度、包管理、形式化验证和自举编译器仍是未来里程碑。九个宿主子系统及其限制见 `docs/REAPER_SYSTEMS.md`。

参阅[语言规范](LANGUAGE.md)、[架构文档](docs/ARCHITECTURE.md)、[AETHER-ANAS 路线图](docs/AETHER_ANAS_ROADMAP.md)、[示例](examples/)和[测试](tests/)。

## 许可证

Apache License 2.0，详见 [LICENSE](LICENSE)。
