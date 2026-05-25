## Parent

.context/bwt-self-index/prd.md

## What to build

实现 FM-index 核心结构，包括 C table、半开前缀语义的 Occ Count、Occ Sample 和 SA Sample。构建时应支持默认采样间隔 32，并允许用户覆盖 Occ 和 SA 的采样间隔，为后续 Index Search 的 backward search 和位置恢复提供完整数据。

## Acceptance criteria

- [ ] C table 覆盖 Indexed Text 的实际字母表，并能用于 backward search 的初始区间定位。
- [ ] Occ Count 明确定义为 BWT 前缀 `[0, i)` 中某符号出现次数，测试覆盖 `i = 0` 和 `i = BWT length`。
- [ ] Occ Sample 能在不存储完整前缀表的情况下回答 Occ 查询。
- [ ] SA Sample 存储选定 BWT row 的 suffix-array value，用于后续 LF Mapping 位置恢复。
- [ ] 默认 Occ 和 SA 采样间隔为 32，构建参数可覆盖，并在索引元数据中保留。

## Blocked by

- .context/bwt-self-index/05-bwt-and-reconstruction.md
