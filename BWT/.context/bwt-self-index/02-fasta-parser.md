## Parent

.context/bwt-self-index/prd.md

## What to build

实现单记录 FASTA 解析能力，使程序能从输入文件读取 Genome Sequence。解析时应忽略 FASTA header 和换行，接受并规范化 IUPAC DNA Symbol 为大写，按精确字符语义保留 `N` 等符号，并拒绝多记录 FASTA 或非法非 DNA 字符。

## Acceptance criteria

- [x] 单记录 FASTA 输入会被解析为清理后的 Genome Sequence，不包含 header 和换行。
- [x] 小写 DNA 符号会统一转为大写，`N` 和其他合法 IUPAC DNA Symbol 按普通字符保留。
- [x] 多记录 FASTA 输入会失败，并给出指向多记录问题的清晰错误。
- [x] 非 DNA 字符会失败，并给出包含输入位置或相关上下文的清晰错误。
- [x] 测试覆盖合法输入、大小写规范化、含 `N` 输入、多记录拒绝和非法字符拒绝。

## Blocked by

- .context/bwt-self-index/01-cpp-cli-skeleton.md
