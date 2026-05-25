## Parent

.context/bwt-self-index/prd.md

## What to build

完成真实 `NC_008253.fna` 输入上的端到端验证、性能记录和 README 收尾。该切片应证明默认 High-Performance SA Construction 可以处理 E. coli 规模输入，常见查询能通过索引搜索并与 direct scan 验证一致，同时 README 能让评审快速构建、运行和理解实验要求覆盖情况。

## Acceptance criteria

- [ ] 对 `NC_008253.fna` 的默认 `build` smoke test 可执行，并记录索引构建耗时、索引大小和关键参数。
- [ ] 至少包含若干真实存在查询和不存在查询的 `search` / `verify` 记录，证明 Search Result 正确。
- [ ] 性能检查说明 Direct Suffix Sorting 仅用于小规模演示，不要求处理完整 5Mbp 输入。
- [ ] README 补齐项目概览、构建命令、CLI 用法、测试命令、真实 FASTA 示例和实验要求覆盖说明。
- [ ] 最终测试命令能从文档中直接复现，且不依赖外部网络服务。

## Blocked by

- .context/bwt-self-index/09-cli-build-search-verify-dump.md
