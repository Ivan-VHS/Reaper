![Ivan-VHS / Reaper](assets/ivan-vhs-brand.svg)

# Reaper

**让系统语言始终看得见机器本身。**

Reaper 是一款系统编程语言与本地开发环境，面向需要在运行时和硬件边界附近编写、检查并演进软件的开发者。项目包含专属的 `.rpr` 源语言、诊断工具、参考执行路径、字节码虚拟机以及实验性的原生编译器路线；每个部分都有独立、明确的成熟度说明。

**适用人群：** 系统程序员、编译器工程师和工具开发者，他们既需要语言表达能力，也要求执行语义透明。

**标志性流程：** `编写 → 检查 → 执行`

- 使用自有词法分析器、解析器和源代码诊断编写 `.rpr` 程序。
- 探索参考执行、字节码虚拟机和编辑器工作流；原生 AOT 仍处于部分实现阶段。
- 通过显式、版本化契约连接工具，而不是依赖隐式副作用。

[语言功能](docs/FEATURES.md) · [流处理配置文件](docs/REAPER_STREAM_PROCESSING_V1.md)（提案）· [完整语言规范](docs/REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md) · [架构](docs/ARCHITECTURE.md) · [Studio 与 IDE](docs/REAPER_IDE.md)

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

---

## 语义权威与实现状态

当前受支持的 `.rpr` 语言子集，其规范行为由 [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md)、机器可读契约、语法配置文件以及版本化的 [一致性测试语料](conformance/README.md) 定义。所有实现都必须遵循这些规范；实现当前的行为不能反过来定义语言。

Python tree-walk runtime 是临时的可执行兼容实现和差分验证基准，不是语言规范的权威，也不是计划长期保留的运行时依赖。Bytecode VM 是独立的执行路径。原生 C17 AOT 编译器目前只支持明确列出的子集。Typed AST/IR 的 schema 和验证器已经存在，但统一的 Typed AST → 已验证 IR → backend 流水线尚未完成；自举编译器和包管理器也仍未完成。通过初始一致性测试语料不代表覆盖了完整语言或实现了完整后端一致性。

| 领域 | 状态 | 范围 |
|---|---|---|
| 当前语言子集的语义基线、参考执行、bytecode VM、模块加载和有界资源记账 | `DONE` | 仅限已文档化且经过测试的子集 |
| 原生 C17 AOT、自举前端、Typed AST/IR 流水线以及 LSP/DAP 语义集成 | `PARTIAL` | 部分实现或结构性契约；不宣称完全一致 |
| 确定性包管理器和完整的自举编译器流水线 | `MISSING` | 尚未在仓库中交付 |

`DONE` 要求已有实现及相关验证。`PARTIAL` 表示仅交付了明确限定的部分。`STUB` 表示占位实现，`MISSING` 表示不存在，`DEPRECATED` 表示已被替代。详见 [Semantic Core 迁移路线图](docs/REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md)。

## 不只是另一个开发工具

- **独立的源语言。** Reaper 提供自己的词法分析器、解析器、源码诊断和 .rpr 程序参考运行时。
- **完整的本地开发循环。** CLI、REPL 和 Windows Studio 基础界面支持编写、检查与快速迭代。
- **编辑器集成。** 标准输入/输出 LSP 与 DAP 服务，可将语言智能和调试工作流连接到兼容编辑器。
- **原生系统方向。** 实验性的 C17 实现与参考运行时并行探索原生编译器路径；目前尚未实现完整功能对等。
- **明确的外部运行时边界。** NOO TAH 将 JavaScript 执行交给官方 Node.js 运行时，而不是悄悄嵌入替代实现。
- **可组合的应用工具。** Jora 工具链探索如何将不同能力组装为专用应用。
- **研究扩展。** HARVEST 定义了版本化领域模块，覆盖创意研究、证据跟踪、音频注释与协作分析。

## 让语义清晰可见

Reaper 面向重视类型、诊断、运行时行为和硬件边界的系统软件开发。参考实现与原生实现是两条独立且明确的路线；实验性原生组件不会被包装成完整兼容。硬件服务和特权操作仍需要各自的契约与实现。

## 开始使用 Reaper

**参考运行时：** Python 3.10–3.12。**可选兼容工具：** Node.js 22/24。**原生路线：** CMake 3.16+ 与 C17 编译器。Windows Studio 需要 Tkinter。

~~~sh
python -m venv .venv
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
~~~

启动 Studio 基础界面或交互式 REPL：

~~~sh
python reaper_desktop.py
python -m reaper --repl
~~~

运行参考运行时测试：

~~~sh
python -m unittest discover -s tests -v
~~~

## 探索语言与工具

[功能](docs/FEATURES.md) · [架构](docs/ARCHITECTURE.md) · [硬件语言](docs/HARDWARE_LANGUAGE.md) · [Studio 与 IDE](docs/REAPER_IDE.md) · [Kora 标准库](docs/KORA.md) · [NOO TAH 运行时桥接](docs/NOO_TAH.md) · [文档索引](docs/README.md)

Jora 与研究扩展见 [Jora 应用工厂](docs/JORA_APPLICATION_FACTORY.md) 和 [HARVEST 集成](docs/HARVEST_REAPER_INTEGRATION.md)。

## 工程准则

行为必须可检查，边界必须明确，参考执行与原生执行必须诚实区分。可组合的契约优先于隐藏的魔法。

贡献前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。安全问题请通过 [SECURITY.md](SECURITY.md) 报告。Reaper 采用 [Apache-2.0 License](LICENSE)。

