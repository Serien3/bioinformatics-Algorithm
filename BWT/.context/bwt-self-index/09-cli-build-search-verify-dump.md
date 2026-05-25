## Parent

.context/bwt-self-index/prd.md

## What to build

串联完整命令行体验，提供 `build`、`search`、`verify` 和 `dump` 子命令。用户应能从 FASTA 构建索引，复用索引执行精确查询，用直接扫描验证查询结果，并查看索引元数据及可选 BWT Reconstruction 检查结果。

## Acceptance criteria

- [ ] `build` 能读取 FASTA 并写出二进制 Index Artifact，支持配置 Occ 和 SA 采样间隔。
- [ ] `search` 能读取已有索引并输出查询的全部 Search Result。
- [ ] `verify` 能读取原始 FASTA 和索引，将 Index Search 与 direct scan 结果比较并报告一致或差异。
- [ ] `dump` 能展示索引版本、Genome Sequence 长度、字母表、采样参数和结构规模，并可选执行 BWT Reconstruction 检查。
- [ ] CLI smoke tests 覆盖四个子命令的成功路径和关键失败路径。

## Blocked by

- .context/bwt-self-index/08-binary-index-io.md
