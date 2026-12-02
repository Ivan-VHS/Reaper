![Ivan-VHS / Reaper](assets/ivan-vhs-brand.svg)

# Reaper

**语义透明、可验证的系统编程语言。**

Reaper 是一种系统编程语言及本地工具链，拥有自己的 `.rpr` 源码格式。它整合专用前端、源码诊断、规范性 Semantic Core、字节码 VM，以及实验性的 C17 原生编译路径。程序含义由语言契约定义，而不是由某个运行时决定。

**适合：** 需要显式类型、效果、执行边界和可复现行为的编译器工程师、系统程序员及工具开发者。

**核心流程：** `编写 → 检查 → 执行 → 验证`

[语言特性](docs/FEATURES.md) · [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md) · [一致性测试集](conformance/README.md) · [架构](docs/ARCHITECTURE.md) · [Studio / IDE](docs/REAPER_IDE.md)

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md)

---

## Reaper 提供什么

- **独立源语言。** 使用专用 lexer、parser 和源码定位诊断编写 `.rpr` 程序。
- **明确的语义规范。** Semantic Core v1、机器可读契约、语法配置和 conformance corpus 是当前受支持语言范围的规范性依据。
- **独立字节码路径。** 通过 Reaper 字节码虚拟机检查和执行程序。
- **本地开发流程。** 使用 CLI、REPL 和 Windows Studio 基础；基于标准输入/输出的 LSP 与 DAP 服务连接兼容编辑器。
- **原生系统方向。** C17 AOT 路径覆盖明确子集，尚不是已验证完全等价的完整 backend。

## 实现状态

| 领域 | 状态 | 含义 |
|---|---|---|
| 语义基线、受支持的 reference 执行、字节码 VM、模块加载和有界资源计量 | `DONE` | 仅对文档明确的语言子集验证 |
| Native C17 AOT、共享 Typed AST → verified IR pipeline、self-hosting 和完整 LSP/DAP 语义集成 | `PARTIAL` | 部分实现或结构契约；不宣称完全等价 |
| 确定性包管理器和完整自举编译器流水线 | `MISSING` | 尚未交付 |

Python tree-walk runtime 是兼容性/reference 实现和差分 oracle，不是 Reaper 语义的定义。VM 与原生编译器是不同的执行路径。seed corpus 通过不代表语言覆盖完整，也不代表 backend 等价。详见[迁移路线图](docs/REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md)。

## 运行保留的 reference harness

以下命令运行当前受支持语言范围内保留的 Python tree-walk 兼容实现。它只是临时 differential oracle，不是语义权威、生产运行时或新 Reaper 功能的依赖。Native C17 AOT 路径仍处于部分实现阶段，因此本仓库不宣称已有完整、可用于生产的原生 runtime。

语言语义以版本化 Semantic Core 和 conformance corpus 为准。新的 runtime/compiler 工作应推进 Reaper 原生实现及其可验证接口，而不是继续扩展 Python reference harness。

保留 harness 的要求：Python 3.10–3.12。原生编译器方向需要 CMake 3.16+ 和 C17 编译器。可选兼容工具：Node.js 22/24。Windows Studio 基础需要 Tkinter。

```sh
python -m venv .venv
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
```

启动 REPL 或 Studio 基础：

```sh
python -m reaper --repl
python reaper_desktop.py
```

运行 reference runtime 测试：

```sh
python -m unittest discover -s tests -v
```

这些命令验证当前 reference 工作流，不代表 native AOT 已实现功能等价。

## 语言与架构

先查看[特性地图](docs/FEATURES.md)，再阅读 [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) 和 [conformance corpus](conformance/README.md)。[编译器流水线](docs/COMPILER_PIPELINE_V1.md)、[依赖优先流程](docs/DEPENDENCY_FIRST_FLOW_V1.md)、[硬件语言](docs/HARDWARE_LANGUAGE.md)及[文档索引](docs/README.md)介绍整体架构。

[Stream Processing profile](docs/REAPER_STREAM_PROCESSING_V1.md) 是已规格化的提案，不表示其中所有原语都已交付。

## 常见问题

**什么定义 Reaper 的行为？** 版本化 Semantic Core、语法和 conformance 契约。各运行时必须遵循它们。

**原生编译器已经完成了吗？** 没有。C17 AOT 仅支持有界子集；完整 backend 等价性和共享 verified IR pipeline 仍待完成。

**Reaper 只是脚本包装器吗？** 不是。它定义自己的源语言和语义契约。兼容工具是实现路径，而不是语言定义。

## 工程原则

语义明确。执行可检查。接口有版本。效果有边界。所有声明都有证据。

贡献前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。安全报告请参阅 [SECURITY.md](SECURITY.md)。Reaper 使用 [Apache-2.0 License](LICENSE)。
