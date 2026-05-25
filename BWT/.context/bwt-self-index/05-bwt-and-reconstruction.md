## Parent

.context/bwt-self-index/prd.md

## What to build

基于 Suffix Array 构建 BWT，并实现从 BWT Reconstruction 恢复 Indexed Text 的能力。该切片需要证明 BWT 是从 Sentinel-backed Indexed Text 正确生成的，并且重构结果包含 Sentinel。

## Acceptance criteria

- [x] BWT 构建逻辑根据 Suffix Array 为每一行取前驱字符，正确处理位置 0 的 Sentinel 边界。
- [x] 已知小样例的 BWT 输出与预期一致。
- [x] BWT Reconstruction 能恢复完整 Indexed Text，包括 Sentinel。
- [x] 测试覆盖重复字符、`banana` 风格样例、`GATTACA`、包含 `N` 的序列和边界长度输入。
- [x] 中文注释说明 BWT 构建规则、重构步骤和 Sentinel 相关不变量。

## Blocked by

- .context/bwt-self-index/04-high-performance-sa.md
