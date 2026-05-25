## Parent

.context/bwt-self-index/prd.md

## What to build

实现基于 BWT 的 Index Search。查询流程应使用 FM-index backward search 得到 BWT interval，再通过 LF Mapping 和 SA Sample 恢复所有 Genome Position。输出必须是精确匹配、零基坐标、升序排列，并且不报告 Sentinel position。

## Acceptance criteria

- [ ] 合法 DNA 查询会返回 Genome Sequence 中所有完整出现位置。
- [ ] 搜索结果按零基 Genome Position 升序输出，而不是 BWT interval 顺序。
- [ ] Sentinel position 永远不会作为 Search Result 输出。
- [ ] 空查询或非法 DNA 查询会清晰失败。
- [ ] 固定样例和随机小序列测试将 Index Search 与独立 direct scan 结果逐一比较。

## Blocked by

- .context/bwt-self-index/06-fm-index-samples.md
