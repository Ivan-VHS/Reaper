# Reaper — 系统语言与开发工作台

> 面向系统与硬件相关编程的 `.rpr` 流程语言、参考运行时，以及正在开发的 C17 原生编译器和工具链。

[![CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/ci.yml?branch=main&label=CI)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml) [![Native C17](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/native-c.yml?branch=main&label=Native%20C17)](https://github.com/Ivan-VHS/Reaper/actions/workflows/native-c.yml) [![Apache-2.0](https://img.shields.io/github/license/Ivan-VHS/Reaper)](LICENSE)

> **Psychoporter 666** — 架构的精确 × 探索的能量 × 可追溯的证据。[共享文档规范](https://github.com/Ivan-VHS/DAK/blob/main/docs/PSYCHOPORTER_DOCUMENTATION_STYLE_V1.md)。  
> **编辑修订 · 2026-11-28：** 更新了文档呈现与导航；保留原有作者身份、许可证条款及第三方归属信息。


<picture><source media="(prefers-color-scheme: dark)" srcset="assets/readme/dashboard.svg"><img src="assets/readme/dashboard-light.svg" alt="Reaper 语言与开发工具" width="100%"></picture>

**项目记录：** Alpha · Python 参考运行时可用 · 原生 C17 编译器路线部分实现 · Python package 0.1.0 · CMake track 0.2.0 · Apache-2.0 · **文档审核：** 2026-11-27 UTC

<p align="center"><img src="assets/reaper-hero.svg" alt="Reaper 系统语言与开发工作台概览" width="100%"></p>
<p align="center"><a href="assets/screenshots/reaper-studio.png"><img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio 截图" width="100%"></a></p>

## HARVEST 创意与研究框架包

HARVEST 为 Reaper 提供 16 个版本化能力模块，涵盖语音特征配置、创作周期、时间线、语言指标、冲突记录、文化背景、证据追踪、音频注释、韵律与押韵指标、专辑结构以及协作与影响关系图。共享核心模块提供契约验证、诊断、快照存储、事务状态转换和同步依赖 DAG。详见 [HARVEST Reaper 集成说明](docs/HARVEST_REAPER_INTEGRATION.md)。在运行时与 CI 证据确认符合性之前，该软件包仍标记为 `authored_unverified`。

## 组件

- Processor Engineering Platform v1：项目/目标清单、Typed Registry 校验、Pytyliki 只读 CPU/ISA 证据，以及当前 scalar C17 主机 AOT 工作流切片。不宣称已实现特定 ISA 代码生成或特权处理器操作。
- 处理器后端原型 v1：五个相互独立、受限的 C17 实现——RV32I 指令编码器、flat-image 链接器、ISA 子集模拟器、组合逻辑 SystemVerilog 发射器和布尔等价性检查器。尚未声明目标处理器或真实硬件资格。
- Reaper 源语言、词法/语法分析器、参考运行时和诊断。
- Neural Contract System v1：版本化模型、数据端口、推理准入、受控学习、联邦、安全、来源和输出行为契约。参考策略模型已实现；不宣称已实现神经网络执行/训练或 C17 原生一致性。
- CLI、REPL、Windows Studio 基础、LSP 与 DAP 服务。
- 实验性 C17 原生实现；当前尚未与参考运行时功能对等。
- NOO TAH 将 JavaScript 执行交给官方 Node.js 运行时。
- Jora 项目脚手架和能力组合；目录中的应用包仍是规范，不是可安装的编辑器。

文档：[Processor Engineering Platform](docs/PROCESSOR_ENGINEERING_PLATFORM.md) · [功能](docs/FEATURES.md) · [架构](docs/ARCHITECTURE.md) · [Hardware Language](docs/HARDWARE_LANGUAGE.md) · [Jora 工厂](docs/JORA_APPLICATION_FACTORY.md) · [Studio](docs/REAPER_IDE.md) · [NOO TAH](docs/NOO_TAH.md)。

`.rpr` 语言采用 flow-first 表达式和 `::` 运算符：左侧值作为第一个参数传递给右侧函数。

~~~reaper
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3]
make result := values :: map(double) :: sum()
emit "result = " ++ text(result)
~~~

安装参考运行时后，可运行仓库中的示例：

~~~sh
python -m venv .venv
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
~~~

## 已实现内容

- **参考语言运行时：** lexer、parser、AST 解释器、CLI/REPL、结构化诊断和有界执行。
- **Canonical IR 与 VM：** 可选的 Python bytecode VM 在 Canonical IR 上执行；默认兼容路径仍为树遍历执行。
- **模块系统：** 版本化 `.rpr` 导入/导出、隔离作用域、导出缓存、依赖图检查和循环诊断。
- **静态分析：** 对现有 AST 子集进行保守类型推断。模块和宿主边界的未知值仍为 `Any`；这还不是完整且可靠的类型系统。
- **资源核算：** heap/打开文件配额、执行上限和确定性清理。这些是运行时防护措施，不是针对恶意程序的安全沙箱。
- **原生 C17 路线：** 部分 lexer/parser、自有 AST、受检 IR、优化器和有限 lowering。Scalar AOT 子集可为已安装的 GCC/Clang 兼容工具链生成 C17；目前不具备参考运行时的完整功能。
- **架构注册表：** 覆盖九个层级的 66 个稳定架构概念，支持精确查询和有界依赖图验证。
- **开发工具：** Windows Studio 基础、stdio LSP/DAP 服务、Kora 辅助库和可选 NOO TAH 集成。NOO TAH 将 JavaScript 执行委托给官方 Node.js 运行时。
- **产品组合：** 参考运行时提供 18 个进程内产品服务。Jora 目录包和 framework 描述不会自动成为可安装应用。

Embedded 工作台可创建和检查 MCU 参考项目，并调用用户自行安装的工具链。它不提供内置固件烧录或实时硬件调试。MMIO 描述符通过宿主提供的总线进行验证，不会映射物理内存。

## 构建与测试

要求：参考运行时需要 Python 3.10+；原生路线需要 CMake 3.16+ 和 C17 编译器；可选兼容性测试需要 Node.js 22/24；Windows Studio GUI 需要 Tkinter。

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

CTest 会运行原生 C 测试；检测到 Python 解释器时，也会运行额外的参考运行时和仓库验证测试。

启动 REPL 或已安装的 Studio：

~~~sh
python -m reaper --repl
reaper-studio
~~~

## 集成与信任边界

- OPlague 设备快照以版本化 JSON 导入，并进行离线比较。
- Pytyliki C ABI 调用必须显式启用，并由调用方选择可信且 ABI 兼容的库。
- VentuSample 通过 manifest 交换素材包：Reaper 只读取声明的元数据，不修改 WAV 资产。
- OCTA-8 联邦记录对等契约，不会创建中心运行时或授予额外权限。

文件系统、进程、网络、时钟、shell 和原生库等副作用必须保持显式或 opt-in。原生 FFI 会在当前进程中执行代码，因此只能加载可信库。

## 文档

- [功能](docs/FEATURES.md) · [架构](docs/ARCHITECTURE.md)
- [原生编译器](docs/NATIVE_COMPILER.md) · [硬件语言](docs/HARDWARE_LANGUAGE.md)
- [运行时限制](docs/RUNTIME_PLATFORM.md) · [Kora 辅助库](docs/KORA.md)
- [Studio 与 IDE](docs/REAPER_IDE.md) · [Jora 工厂](docs/JORA_APPLICATION_FACTORY.md)
- [实现路线图](docs/IMPLEMENTATION_ROADMAP.md) · [文档索引](docs/README.md)
- [NOO TAH JavaScript boundary](docs/NOO_TAH.md)
- [Shared ecosystem standards](https://github.com/Ivan-VHS/DAK/blob/main/docs/UNIFIED_DOCUMENTATION_STANDARD.md)

[贡献指南](CONTRIBUTING.md) · [安全策略](SECURITY.md) · [Apache-2.0 许可证](LICENSE)

## 相关数学研究

[维尤年科 K3 理论 v0.4.0 提案](https://github.com/Ivan-VHS/Kaskad/pull/36)记录了基数 1000 完备化的 CRT 分解及唯一的无限位置系数序列。这只是外部数学参考；不会增加 Reaper 语法、运行时、编译器、标准库、ABI 或构建依赖。详见[本地研究说明](docs/VYUNENKO_K3_RESEARCH_REFERENCE.md)。
