# BWT Self-Index

本项目为生物大数据算法实验实现基因组序列的自索引表示。程序读取单记录 FASTA，构建 Sentinel 支持的 Indexed Text、后缀数组、BWT、C table、Occ Sample 和 SA Sample，并使用 FM-index backward search 查找 DNA 查询序列的所有零基坐标。

核心实现使用 C++17，默认后缀数组路径为倍增算法；直接后缀排序路径保留给小规模实验演示和正确性验证，不要求处理完整 5Mbp 级输入。

## Build

```bash
make
make test
```

如果本机安装了 CMake，也可以使用：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## CLI

```bash
./build/bwt_index help
./build/bwt_index build <input.fna> <output.bwti> [--direct] [--occ-interval N] [--sa-interval N]
./build/bwt_index search <index.bwti> <query>
./build/bwt_index verify <input.fna> <index.bwti> <query>
./build/bwt_index dump <index.bwti> [--check-reconstruct]
```

示例：

```bash
make
./build/bwt_index build NC_008253.fna /tmp/NC_008253.bwti
./build/bwt_index search /tmp/NC_008253.bwti AGCTTTTCATTCTGACTGCA
./build/bwt_index verify NC_008253.fna /tmp/NC_008253.bwti GATTACA
./build/bwt_index dump /tmp/NC_008253.bwti --check-reconstruct
```

`build` 默认使用 `--occ-interval 32` 和 `--sa-interval 32`。`search` 每行输出一个升序零基 genome position；没有命中时输出为空。`verify` 会用独立 direct scan 与索引搜索结果逐项比较。

## Real FASTA Smoke Record

在当前环境中对 `NC_008253.fna` 执行默认构建：

```text
genome_length          4938920
indexed_length         4938921
sa_algorithm           doubling
occ_sample_interval    32
sa_sample_interval     32
bwt_length             4938921
elapsed_seconds        4.87
max_rss_kb             109316
index_size             27M
```

已验证的真实查询：

```text
query AGCTTTTCATTCTGACTGCA
search result: 0
verify: index_count=1, direct_count=1, ok

query GATTACA
verify: index_count=244, direct_count=244, ok
first positions: 24797, 82185, 125778, 186670, 188849

query ACGTACGTACGTACGTACGTACGTACGT
verify: index_count=0, direct_count=0, ok
```

`dump --check-reconstruct` 对同一索引输出：

```text
format_version          1
alphabet                $ACGT
reconstruction_ok       yes
```

## Requirement Coverage

- FASTA：只接受单记录输入，去除 header 和换行，DNA/IUPAC 字符统一大写，非法字符报错。
- Indexed Text：在 genome 末尾追加唯一 Sentinel，Sentinel 排序小于普通 DNA 字符。
- SA：实现直接后缀排序和默认倍增 SA 构建；后缀只用起点表示，不复制后缀字符串。
- BWT：由 SA 构建 BWT，并支持从 BWT 重构 Indexed Text。
- FM-index：构建 C table、半开前缀语义 `Occ(ch, [0, i))`、Occ Sample 和 SA Sample。
- Search：使用 backward search 得到 BWT interval，再经 LF Mapping 和 SA Sample 恢复 genome position，结果升序且不输出 Sentinel position。
- Index Artifact：二进制索引包含 magic、版本、长度、字母表、采样参数、BWT、C table、Occ Sample 和 SA Sample；默认不保存原始 genome sequence。
- Tests：`make test` 覆盖固定样例、随机小序列、二进制 I/O、CLI smoke 和错误路径；不依赖外部网络服务。
