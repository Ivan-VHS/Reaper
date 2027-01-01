# Reaper — 常见问题

## 应该使用哪种文件扩展名？
规范源代码使用 .rpr。乌克兰语 KA 源代码配置使用 .ka，并映射到相同的规范语义。

## :: 运算符是什么意思？
它按明确顺序组合转换步骤。受支持的形式请参阅语言示例和 Semantic Core 文档。

## 运行程序前需要先检查吗？
需要。使用 python -m reaper --check FILE.rpr 解析和分析源文件，但不执行它。

## Python runtime 是参考实现吗？
是。它定义受支持语言子集的行为语义。backend 之间的兼容性必须通过 conformance 测试确认。

## 原生 C17 编译器支持 Reaper 的全部功能吗？
不支持。原生编译器只实现经过检查的有限子集。能在参考运行时运行的程序，未必能由原生 backend 支持。

## 有 Reaper Studio 是否意味着 LSP/DAP 和 native backend 已完全实现？
不是。IDE、LSP、DAP 和 backend 的能力分别跟踪。请查阅功能矩阵和 IDE 指南。

## 如何运行主要验证流程？
在仓库根目录运行 make verify-all，并检查实际执行的目标。构建成功只证明该次构建实际覆盖的目标和测试案例。
