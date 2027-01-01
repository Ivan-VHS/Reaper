# Reaper — 入门指南

本指南介绍 Reaper 语言、参考运行时和开发工具的基本使用方法。

## 1. Reaper 是什么

Reaper 是一种面向流程组合的编程语言及编译工具链。标准源文件使用 .rpr 扩展名；乌克兰语 KA 源代码配置使用 .ka，但遵循相同的规范语义。:: 运算符按明确顺序组合转换步骤。

受支持语言子集的参考语义由 Python runtime 定义。原生 C17 编译器目前只支持经过检查的有限子集：某个语法能由参考运行时执行，并不代表所有 backend 都支持它。

## 2. 环境要求

- Python 3.10 或更高版本。
- Git。
- 构建原生目标需要 CMake 3.16+ 和支持 C17 的编译器。

## 3. 从源码安装

在仓库根目录运行：

~~~sh
python -m pip install -e .
python -m reaper --help
~~~

## 4. 检查并运行程序

只检查源文件，不执行程序：

~~~sh
python -m reaper --check examples/flow.rpr
~~~

通过 Python 参考运行时执行：

~~~sh
python -m reaper examples/flow.rpr
~~~

最小示例：

~~~rpr
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4, 5]
make doubled := values :: map(double)
emit doubled
~~~

完整参数列表请运行 python -m reaper --help。执行陌生代码前，建议先使用 --check。

## 5. 启动 Reaper Studio

在仓库根目录运行：

~~~sh
python reaper_desktop.py
~~~

安装软件包后，也可以尝试：

~~~sh
reaper-studio
~~~

编辑器、LSP、DAP 和各 backend 的能力分别跟踪；IDE 中存在某项功能不代表不同 backend 已实现一致支持。

## 6. 验证修改

~~~sh
make verify-all
make build
make test
~~~

进一步阅读：[Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md)、[Compiler Pipeline](docs/COMPILER_PIPELINE_V1.md)、[Studio 指南](docs/REAPER_IDE.md) 和 [CONTRIBUTING.md](CONTRIBUTING.md)。

## 首次贡献检查清单

维护 parser、语义、IR、runtime 和 backend 契约。语言变更应增加 conformance 测试，明确记录不支持的语法，并注明实际验证过的 backend。
