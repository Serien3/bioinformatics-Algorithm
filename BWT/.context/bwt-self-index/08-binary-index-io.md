## Parent

.context/bwt-self-index/prd.md

## What to build

实现可复用二进制 Index Artifact 的保存与加载。索引文件应包含格式 magic、版本、Genome Sequence 长度、字母表元数据、采样参数、BWT、C table、Occ Sample 和 SA Sample，使 Index Search 不需要每次重新构建 BWT。

## Acceptance criteria

- [ ] `build` 产生的二进制索引文件可以被后续加载并用于查询。
- [ ] 索引文件包含 magic、版本和参数元数据，加载不兼容或损坏文件时会清晰失败。
- [ ] 加载后的索引搜索结果与同一输入上内存构建的索引搜索结果一致。
- [ ] 索引文件默认不存储原始 Genome Sequence，除非实现过程中记录了必须存储的理由。
- [ ] 测试覆盖保存、加载、元数据保持、损坏 magic 或版本不匹配的错误路径。

## Blocked by

- .context/bwt-self-index/06-fm-index-samples.md
- .context/bwt-self-index/07-index-search.md
