## Parent

.context/bwt-self-index/prd.md

## What to build

实现默认 High-Performance SA Construction 路径，用于完整 E. coli 规模输入的日常索引构建。该路径应与 Direct Suffix Sorting 在小样例上产生相同 Suffix Array，并使用适合 5Mbp 级别输入的连续存储和低额外分配策略。

## Acceptance criteria

- [x] 默认构建路径使用高性能后缀数组算法，而不是直接后缀排序。
- [x] 小规模固定样例和随机样例中，高性能路径与 Direct Suffix Sorting 输出完全一致。
- [x] 算法在 Indexed Text 上运行，保留 Sentinel suffix 的排序语义。
- [x] 对 `NC_008253.fna` 的 smoke build 可以在实际可接受时间内完成或至少记录可复现的性能检查命令。
- [x] 关键数据结构和算法阶段有中文注释说明，避免不必要的后缀字符串复制、虚分派和逐符号堆分配。

## Blocked by

- .context/bwt-self-index/03-indexed-text-direct-sa.md
