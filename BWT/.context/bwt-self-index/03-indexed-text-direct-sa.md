## Parent

.context/bwt-self-index/prd.md

## What to build

构建 Sentinel 支持的 Indexed Text，并实现实验要求中的 Direct Suffix Sorting 路径。该路径应以 suffix start position 表示所有后缀，对 Indexed Text 中全部后缀进行字典序排序，生成 Suffix Array，用于小规模演示和验证。

## Acceptance criteria

- [x] Genome Sequence 后会追加唯一 Sentinel，且 Sentinel 排序早于所有 DNA Symbol。
- [x] Direct Suffix Sorting 对 Indexed Text 的全部后缀起始位置排序，不复制完整后缀字符串。
- [x] 生成的 Suffix Array 包含 Sentinel suffix，并覆盖 Indexed Text 的每一个起始位置。
- [x] 小样例测试验证后缀顺序确实满足 Indexed Text 上的字典序。
- [x] 核心算法步骤、Sentinel 不变量和复杂度限制有中文注释说明。

## Blocked by

- .context/bwt-self-index/02-fasta-parser.md
