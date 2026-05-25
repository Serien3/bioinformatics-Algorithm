## Parent

.context/bwt-self-index/prd.md

## What to build

建立可构建、可测试的 C++ 命令行项目骨架，为基因组自索引实验提供统一入口。项目需要支持后续接入 `build`、`search`、`verify`、`dump` 子命令，包含基础测试入口和简洁 README 初稿，并保持模块边界适合后续扩展 FASTA 解析、后缀数组、BWT、FM-index 和索引 I/O。

## Acceptance criteria

- [x] 项目可以用 README 中记录的命令完成本地构建。
- [x] 命令行程序存在统一入口，并能对未知子命令或缺失参数给出清晰错误。
- [x] 测试结构可以从构建系统运行，至少包含一个验证测试框架可工作的 smoke test。
- [x] README 初稿说明项目目标、构建命令和当前可用命令。
- [x] 代码组织为后续算法模块预留清晰边界，并包含必要的中文注释说明模块职责。

## Blocked by

None - can start immediately
