
<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="assets/readme/hero-banner-dark.svg"><source media="(prefers-color-scheme: light)" srcset="assets/readme/hero-banner-light.svg"><img src="assets/readme/hero-banner-light.svg" alt="Reaper 系统编程语言与开发工作台" width="880"></picture></p>
<h1 align="center">Reaper — 系统编程语言与开发工作台</h1>
<p align="center"><strong>Flow-first 语言，提供 Python 参考运行时、CLI、Windows Studio、stdio LSP/DAP 服务，以及独立演进的部分 native C17 路径。</strong></p>
<p align="center"><a href="https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml"><img alt="Python CI" src="https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/ci.yml?branch=main&style=flat-square&label=Python%20CI"></a> <a href="https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml"><img alt="Windows Studio" src="https://img.shields.io/github/actions/workflow/status/Ivan-VHS/Reaper/desktop-build.yml?branch=main&style=flat-square&label=Windows%20Studio"></a> <a href="LICENSE"><img alt="Apache-2.0" src="https://img.shields.io/github/license/Ivan-VHS/Reaper?style=flat-square"></a></p>

[快速开始](#快速开始) · [Revival 更新](#文档-revival-更新) · [视觉概览](#视觉概览) · [架构](#架构) · [文档索引](docs/README.md)

> **实现边界：**Python runtime 是可执行的兼容参考实现。Native C17 lexer/parser/IR/lowering 仅部分实现，并非完整编译器或通用机器码后端。Studio 仅支持 Windows。LSP/DAP 是本地 stdio 服务，不是托管 API。

### Jora 应用工厂

**状态：**已提供 Python 参考运行时、CLI/REPL、Windows Studio 基础、stdio LSP/DAP 服务及部分原生 C17 路线。原生编译器功能对等和特权硬件服务尚未完成。

## 组件

- Reaper 源语言、词法/语法分析器、参考运行时和诊断。
- CLI、REPL、Windows Studio 基础、LSP 与 DAP 服务。
- 实验性 C17 原生实现；当前尚未与参考运行时功能对等。
- 为 111–130 号操作提供版本化的原生系统运行时契约、边界校验器，以及用于特权操作的适配器接口。
- NOO TAH 将 JavaScript 执行交给官方 Node.js 运行时。
- Jora 项目脚手架和能力组合；目录中的应用包仍是规范，不是可安装的编辑器。
- RAAEF 是一个独立开发分支，提供类型化美学配置文件、HIR/MIR/LIR 及架构、设计和源码演进规划；运行时验证与通用 native backend 集成仍待完成。
- [统一框架目录](frameworks/README.md)列出已发现的框架家族及其 PR 状态；未合并的 PR 不视为 main 的功能。

文档：[美学与架构演进](docs/AESTHETIC_EVOLUTION.md) · [框架目录](frameworks/README.md) · [功能](docs/FEATURES.md) · [架构](docs/ARCHITECTURE.md) · [Hardware Language](docs/HARDWARE_LANGUAGE.md) · [Jora 工厂](docs/JORA_APPLICATION_FACTORY.md) · [Studio](docs/REAPER_IDE.md) · [NOO TAH](docs/NOO_TAH.md)。

## 快速开始

**环境要求：**Python 3.10+、Git。Studio 需要 Tkinter。仅构建部分 native 路径时才需要 CMake 3.16+ 和 C17 编译器。NOO TAH 可选 Node.js。

    python -m venv .venv
    python -m pip install -e .
    python -m reaper --check examples/flow.rpr
    python -m reaper examples/flow.rpr

启动 Windows Studio：

    python reaper_desktop.py
    python -m reaper --repl

运行测试：

    python -m unittest discover -s tests -v

## 文档 Revival 更新

| 之前 | Revival 文档 |
|---|---|
| 单一静态横幅 | 浅色/深色主题匹配的 SVG Hero |
| Python runtime 与 native compiler 容易混淆 | 明确区分 Python 参考实现和部分 native C17 |
| Studio 截图与数据流程图混在一起 | 真实 Windows Studio 截屏与单独标注的流程示意图 |
| 功能描述过于笼统 | 明确服务、平台和语言工具的限制 |
| 导航冗长 | 主题索引、信息架构地图和发布规范 |

- [实现路线图](docs/IMPLEMENTATION_ROADMAP.md)
- [Kora 标准库助手](docs/KORA.md)
- [文档索引](docs/README.md)
- [生态共享标准](https://github.com/Ivan-VHS/DAK/blob/main/docs/SHARED_STANDARDS.md)

[贡献指南](CONTRIBUTING.md) · [安全策略](SECURITY.md) · [Apache-2.0 许可证](LICENSE)
