# Reaper：面向流程的编程语言

<p align="center"><strong>语言核心 / 工具链 / STUDIO</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · REAPER</sub></p>


Reaper 是语言基础设施，将人工编写的源代码转换为结构化、可检查的程序意图；编辑器、编译器、运行时和集成是同一契约驱动工具链中的独立阶段。

## 2. ⚔️ 主权宣言

CLI 和 Studio 在本地运行，但当前工具链需要文档规定的 Python 包/运行时。ImageForge 是可选本地服务，不附带基础模型权重。不宣称零依赖或完全自托管编译。

- **.SPIT：** 统一的 C# 14 / .NET 10 程序集，核心功能为 **Project Compass & Impact Radar**。它静态绘制 .NET 工作区的项目/包依赖图，追踪直接与传递影响范围，发现 NuGet 版本漂移、缺失的项目引用和依赖环，并生成绑定工作区摘要的审查计划。提供 `spit doctor`、`spit impact` 和 `spit plan` 命令。分析为只读操作：不会执行项目代码，也不会修改文件。[规范](docs/SPIT_V1.md)。
- **NuGet 分发：** 已准备 `Reaper.SPIT`（C# 库）和 `Reaper.SPIT.Tool`（全局 `spit` 命令）两个包。公开发布还需要经过审查的版本、可用的包 ID，以及 GitHub Actions 中的 `NUGET_API_KEY` 密钥。[发布说明](docs/SPIT_NUGET.md)。

## 3. 🩸 血契规范

- 打开或保存 `.rpr` 不会隐式执行源代码。
- 已定义的 `RPR-E####` 诊断标识必须保持稳定。
- RPR File Editor 使用同目录原子保存，并拒绝符号链接目标。
- 分别跟踪编译器、运行时、自举和打包的成熟度。
- 没有兼容后端和已安装模型时，不宣称发生了本地推理。

## 4. 🔮 APEX 阶段路线图

当前：语言前端、诊断、CLI、Studio 和安全 RPR 编辑器。下一阶段：编译器/运行时一致性、符合性 fixture 和版本化集成契约。Apex 目标：具备可复现构建和稳定跨项目 IR/ABI 边界的成熟原生工具链；这是路线图，不是当前保证。

## 5. ⚙️ 自举链

文档流程以 editable 模式安装 Python 包，检查小型 `.rpr` 程序，再进入编辑器和运行时工作流。ImageForge 按需单独安装。不宣称 C89 种子编译器或无依赖原生自举。

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper --help
~~~

## 6. 🛡️ 威胁模型矩阵

| 威胁面 | 控制 / 响应 | 边界 |
|---|---|---|
| 意外执行源码 | 将编辑/保存/格式化与执行分离。 | 安全保存不是代码执行沙箱。 |
| 符号链接/路径重定向 | RPR 编辑器采用同目录原子替换并拒绝符号链接目标。 | 其他文件操作仍受操作系统权限约束。 |
| 不可信模型/provider 输入 | ImageForge 本地且需 opt-in；验证后端和模型可用性。 | 模型权重和后端需单独安装。 |

## 7. 📐 一致性向量

一致性路径包括语言示例、解析器/类型诊断、回归 fixture、编辑器文件安全测试和 CLI 检查。没有对应测试套件和 CI run，不宣称编译器或自举通过率。

~~~sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper --help
python -m pytest
~~~

以下命令定义可复现的验证路径，并非对通用通过率的承诺。当前状态应以对应 commit 的 CI workflow run 为准。

## 8. 🗣️ 错误方言

诊断体系在已定义的地方使用稳定 `RPR-E####` 标识。编辑器错误应保留文件路径、行列、操作和 OS error。不要把解析器、类型、运行时、原生编译和打包错误合并为一个状态。

保留子系统、操作、输入上下文、原生错误详情和可执行的恢复建议。仅在项目实际定义稳定数字代码时才使用；本文不会虚构错误代码体系。

## 9. 🧬 ABI / 类型代数

`.rpr` 是语言源代码契约。诊断、编辑器操作、运行时接口和 ImageForge provider 边界是独立类型化表面。跨项目集成必须固定 schema 版本。

## 10. ⏳ 时间锚点

- **Anchor date:** 2026-12-28
- **Baseline commit:** `efb9d17044465b736b31d5c6a90674e2faa55726`
- **Git tree object:** `b44f578f2bbe95ed7ed8dc0c9bc527d1c6a1decf`
- **Digest semantics:** native Git object ID; not relabelled as SHA-3 or a release signature.

下方的 commit 和 Git tree ID 标识本次 README 改版所依据的精确仓库快照。它们是原生 Git 对象标识，不是虚构的 SHA-3 摘要，也不代表已签名发行版。

## 11. 🎭 美学原型

Dark Architect / Language Foundry：墨黑编辑表面、严格字体层次、精确诊断、克制金属色强调和极低视觉噪声。README 风格不强制 Studio 的所有设计 token。

## 12. 🔄 生态共生

Reaper 是 DIND production plan、OPlague 证据 work order、Noi 工作流契约和其他本地集成的语言与自动化层。ImageForge 提供可选本地图像推理；审核与制作决策由消费方负责。

## 13. 🪦 反模式墓园

不允许打开文件时隐式执行。不宣称当前前端已是完整原生编译器。不附带模型权重。没有隐藏云推理。不得混淆语法检查、执行、编译和打包。

## 14. 📜 许可证即契约

Apache License 2.0。保留 LICENSE、NOTICE 和第三方声明。专利、署名、再分发和商标事项以实际 Apache-2.0 文本为准；README 不增加专有契约。

## 15. ✍️ 作者签名

仓库所有者 / 维护者标识：`Ivan-VHS`。本 README 不声明个人 GPG 指纹。请通过 GitHub commit 验证元数据核验提交签名。

**Maintainer seal:** Ivan-VHS · **Repository:** Reaper · **Edition:** Sovereign 2027

---

<p align="center"><sub>Cold clarity. Explicit boundaries. Verifiable claims. No decorative promises.</sub></p>
