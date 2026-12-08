# Reaper 应用基础项目与用户体验

此目录包含六个具有确定性领域函数和本地演示的 Reaper 应用基础项目。MEMENTO 是构建在 Pomni 之上的专用可安装浏览器体验，不会创建第二套笔记领域，也不代表原生 DAK 应用程序。

| 产品 | 职责 |
|---|---|
| Omni | 统一工作空间、注册表与服务概览 |
| Pomni | 笔记、任务、提醒与个人知识管理 |
| LoLo | 本地通信与需明确同意的消息队列 |
| PePe | 文件与数字资产管理 |
| Hyper-kinetic Charge | 只读遥测与安全性能建议 |
| Judo | 权限审查与安全态势报告 |\n| MEMENTO | 基于 Pomni 的动态便签体验：依赖关系、回访时间点与低干扰提醒（响应式 PWA） |

## 目录结构与所有权

每个产品有独立目录和版本化应用契约：

- `domain.rpr` — 纯确定性的领域与策略函数；
- `main.rpr` — 本地演示入口；
- `checks.rpr` — 小型 PASS/FAIL smoke 场景；
- `application.contract.json` — 源码目标、成熟度、安全边界和计划行数预算。

## 规划规模

每个产品的目标是 20,000 行 Reaper 源码，六个产品合计 120,000 行。第一阶段刻意保持为精简基础，不通过无意义代码填充行数。实际行数必须从源码和 CI 中测量，不能从目标值推断。

## Runtime 边界

当前阶段尚不提供 DAK 原生 GUI、持久化存储、DOM 服务生命周期、后台任务、网络传输、文件索引、实时硬件遥测、性能调优或权限变更。应用代码目前只处理调用方传入的确定性数据。

系统副作用必须通过版本化 DOM/DAK host 契约接入，并具备显式 capability、用户同意、配额、诊断和错误处理。不得隐式访问文件系统、网络、进程、设备或提升权限。MEMENTO 浏览器壳使用浏览器配置文件范围的本地存储与 Service Worker 缓存；它不提供原生 DAK UI、浏览器完全关闭后的定时提醒或推送投递服务。

## 验证状态

`checks.rpr` 定义了 smoke 场景；其执行状态必须由 CI 证明。MEMENTO 另有 Node policy 测试和 Chromium 交互 smoke 记录；其 Reaper `.rpr` policy 仍需 reference runtime CI 证据。源码进入 Git 不代表编译通过、测试通过或产品完成。

## 状态词汇

- `DONE` — 行为已交付且相关验证通过。
- `PARTIAL` — 仅交付了有界子集或契约，应用 backend 尚未完成。
- `STUB` — 占位行为。
- `MISSING` — 尚不存在。
- `DEPRECATED` — 已被替代。

Descriptor、payload validator 或 smoke 场景本身不能证明 DAK 应用已经可运行。
