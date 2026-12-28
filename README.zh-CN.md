# Reaper

<p align="center"><strong>通用系统编程语言与开发工具链。</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md)</p>

<p align="center"><img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio desktop preview" width="100%"></p>

[Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/Reaper@main/PROJECT_ATLAS.html) · [Machine-readable manifest](project-atlas/atlas.json) · [Atlas builder](tools/project_atlas.py)

## 项目概览

Reaper 是面向可读系统代码和应用代码的语言及工具链项目。仓库整合语言前端、参考运行时、编译器与工具链开发、诊断、符合性测试、命令行工作流和 Reaper Studio。语言、编辑器、诊断模型和生态集成共同构成一个连贯的开发工具链，但各组件的实现成熟度分别跟踪。

## 核心能力

- 明确的语言语法与类型化程序结构。
- 用于语言行为的诊断信息和符合性测试。
- 命令行工作流与桌面 Studio 环境。
- RPR File Editor：多份 `.rpr` 文档、语法高亮、规范解析器/类型诊断、安全保存和保留 token 的格式化。
- ImageForge：离线本地图像生成、模型注册表、推理运行时、Reaper Studio UI，以及供获准集成使用的 loopback API。
- Repository Intelligence：范围受限的项目分析、依赖审查、路径漂移检测和仅供审查的重构计划。

## 组件如何协同

语言前端定义源代码的解析和检查方式。编译器、运行时和自举能力具有不同成熟度，应分别评估。Reaper Studio 是桌面集成界面；CLI 适用于脚本化检查。RPR File Editor 与执行刻意分离：打开、格式化或保存源文件不会执行它。ImageForge 负责本地模型加载和推理；使用它的应用负责创作上下文和人工审核。

A practical development loop: undefined

## RPR File Editor

可通过 Reaper Studio → Internal Products → RPR File Editor、工具栏或 `Ctrl+Shift+R` 打开编辑器。支持多个 `.rpr` 标签页、UTF-8 打开/保存、文档大小限制、语法高亮、规范解析器/类型诊断（`F5`）以及保留 token 的格式化（`Ctrl+Shift+F`）。保存采用同目录原子替换，并拒绝符号链接目标。编辑源代码不会隐式执行它。详见 `docs/RPR_FILE_EDITOR.md`。

## 本地 ImageForge 服务

如需本地图像生成，请安装可选组件 `python -m pip install -e '.[imageforge]'`，然后启动 loopback 服务：`reaper-imageforge serve --host 127.0.0.1 --port 8765`。项目不附带基础模型权重。模型是否可用、VRAM 需求、推理速度和输出质量取决于本地后端及所选模型。生成图像只是候选素材，不能证明动画或影片已经完成。

## 快速开始

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper --help
~~~

仅在需要本地图像生成时安装 ImageForge 可选组件。模型文件与 Python 包分开管理。

## 验证与证据

测试通过只能证明相应命令在该提交版本和环境中实际覆盖的行为。编译器、运行时、自举能力、桌面打包和外部推理必须作为不同能力分别测试。保留稳定的诊断标识符，为无效语法和有效语法都添加回归 fixture，并记录确切命令。不要将计划、预览或源代码级检查描述成已完成的原生构建或媒体渲染。

- 扩展程序前，先运行小型语言检查。
- 验证诊断代码稳定性，并同时测试正向和负向情况。
- 将源代码验证、运行时执行、原生编译和媒体渲染视为不同阶段。
- 在自动化工作流中明确记录外部依赖和审批。

## 状态与边界

编译器、运行时、自举能力和桌面打包的成熟度分别跟踪。下方命令要求 checkout 或安装环境中存在相应 Python 包/运行时。ImageForge 不附带模型权重。源文件检查成功并不意味着已生成原生可执行文件；production 计划有效也不意味着服务提供商已经完成媒体渲染。

Reaper 工具链仍在持续演进。将某项能力用于生产流程前，请查看当前功能文档和 Releases。

## 贡献与安全

在编写大型程序前，先通过语言指南和小型 fixture 了解当前语法。诊断规则发生变化时，应保留稳定代码，并为触发问题的输入和相邻的有效输入添加 fixture。编辑器保存、解析器检查、运行时执行、原生编译和打包是不同的能力声明，应分别验证。使用 ImageForge 时，请记录模型标识、后端版本、配置和批准状态；计划被接受不代表本地推理已经执行。

编辑器的安全保存功能可降低意外写入符号链接目标的风险，但它并不是源代码执行沙箱。ImageForge 本地服务默认绑定 loopback，并且需要兼容的本地后端和单独安装的模型权重。不要将模型文件、生成媒体、令牌或私人用户数据提交到 Git。启用外部工作流和网络集成前，应明确审查其行为。

将改动限定在语言、编译器、运行时、Studio、编辑器或明确命名的集成范围内。同步更新对应契约、测试和用户文档。优先使用确定性 fixture 和最小复现。高质量 issue 应包含预期行为、实际行为、Reaper 修订版本、Python/工具链版本、操作系统和确切命令。高质量 pull request 应说明已验证的内容以及仍依赖主机环境的部分。

## 文档

[语言概览](LANGUAGE.md) · [架构](ARCHITECTURE.md) · [快速开始](GETTING_STARTED.md) · [RPR File Editor](docs/RPR_FILE_EDITOR.md) · [ImageForge](docs/IMAGEFORGE_V1.md) · [Repository Intelligence](docs/REAPER_REPOSITORY_INTELLIGENCE_V1.md) · [发行版本](https://github.com/Ivan-VHS/Reaper/releases) · [许可证](LICENSE) · [许可与协作](LICENSING_AND_COLLABORATION.md)

---

<p align="center"><sub>Reaper · Systems programming language · Developer toolchain · Four-language documentation</sub></p>
