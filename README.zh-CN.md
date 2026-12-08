# Reaper — 面向数据流的系统编程语言与开发环境

Reaper 是一种具有 .rpr 源语法、Semantic Core、解析器、诊断系统和 Reaper Studio 的数据流系统语言。它面向需要显式数据流动、类型化操作、声明式 effect 和可验证编译器行为的工程师。

## 语言契约

Reaper 程序是可检查的类型化数据流，其阶段、值、状态转换和 effect 都有明确语义。规范由 Semantic Core 与一致性测试语料定义，而不是由某一个实现定义。

- :: 运算符明确表达阶段顺序和数据传递。
- 类型语义独立于具体 runtime 定义受支持的源代码形式。
- 前置条件、后置条件和不变量属于程序行为的一部分。
- I/O、状态和特权操作需要显式契约及责任边界。
- 诊断具有稳定标识和源代码位置。
- 后端兼容性只由已经通过 conformance 测试的用例证明。

## 工具链与当前成熟度

| 表面 | 当前边界 |
|---|---|
| Lexer、parser、语义契约和诊断 | Semantic Core 定义的受支持子集已实现 |
| CLI、REPL、Reaper Studio、LSP 和 DAP | 可用工具；各自功能覆盖情况单独跟踪 |
| Bytecode VM 和 typed IR | 开发中；只有经过验证的阶段才构成执行保证 |
| Native C17 compiler/runtime | 部分编译器子集；不代表完整语言、object、ABI 或 runtime parity |
| VOLT//15 native backend | 已实现子集，使用 intrinsic-gated runtime ABI |
| 硬件服务与目标平台后端 | 尚未完成；规格文件不等于真实硬件执行证据 |

## 构建与验证

**要求：** Python 3.10+、CMake、支持 C17 的编译器和 Git。

以 editable 模式安装包并启动 Reaper Studio：

    python -m pip install -e .
    reaper-studio

运行仓库验证入口：

~~~sh
make verify-all
~~~

语言示例位于 [examples/flow.rpr](examples/flow.rpr)，展示 craft 声明、yield、make、:: 流组合和显式迭代。

目前主线 CI 和实时截图流程近期报告了失败。这里的命令是标准入口，并不表示当前 mainline 的所有检查都已通过。

## Reaper Studio 与开发者界面

Studio 为源文件、语义检查、诊断、构建输出、测试、调试和终端提供以编辑器为中心的工作区。矢量图展示目标信息层级；已保存的 Windows 截图展示较早的一次真实应用会话。

Studio 可用不代表每个编译器阶段都已完成。UI、语言支持、后端 parity 和特权 effect 分别维护成熟度状态。

## 架构导航

    .rpr source
       │
       ▼
    Lexer → Parser → Semantic Core → Typed IR
                                  ├─ Reference execution
                                  ├─ Bytecode VM
                                  └─ Native C17 subset
                                       │
                                       ▼
                             target-specific evidence

规范语义归 Semantic Core 所有。Python reference runtime 是兼容与 bootstrap 路径，不是语言定义或 production runtime 权威。

## 工程边界

- 测试通过只证明测试覆盖的语法、输入和 backend。
- C17 构建不代表完整 .rpr 支持、object/ABI 兼容或操作系统内执行。
- DABI64 和处理器操作需要独立契约及目标平台验证。
- 提案、目录和路线图不能证明功能已经交付。

参阅 [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md)、[功能矩阵](docs/FEATURES.md)、[一致性测试语料](conformance/README.md)、[编译器流水线](docs/COMPILER_PIPELINE_V1.md)和 [Studio 指南](docs/REAPER_IDE.md)。

修改语法、语义、IR、runtime 或 backend 前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。漏洞请通过 [SECURITY.md](SECURITY.md) 报告。Reaper 使用 [Apache-2.0](LICENSE) 许可证。