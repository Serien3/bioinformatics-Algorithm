#include "fm_index.hpp"

#include "fasta.hpp"
#include "indexed_text.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace bwt {
namespace {

std::uint32_t checked_interval(std::uint32_t value, const char* name) {
    if (value == 0) {
        throw std::invalid_argument(std::string(name) + " 必须大于 0");
    }
    return value;
}

void validate_bwt_text(const std::string& bwt_text) {
    if (bwt_text.empty()) {
        throw std::invalid_argument("FM-index 构建失败：BWT 不能为空");
    }
    if (std::count(bwt_text.begin(), bwt_text.end(), kSentinel) != 1) {
        throw std::invalid_argument("FM-index 构建失败：BWT 必须包含唯一 Sentinel");
    }
    if (bwt_text.size() > static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max())) {
        throw std::invalid_argument("FM-index 构建失败：文本过长");
    }
}

}  // namespace

FmIndex::FmIndex(std::string bwt_text,
                 const std::vector<std::uint32_t>& suffix_array,
                 std::uint32_t occ_sample_interval,
                 std::uint32_t sa_sample_interval)
    : metadata_{checked_interval(occ_sample_interval, "Occ 采样间隔"),
                checked_interval(sa_sample_interval, "SA 采样间隔"),
                static_cast<std::uint32_t>(bwt_text.size()),
                static_cast<std::uint32_t>(bwt_text.size() - 1)},
      bwt_text_(std::move(bwt_text)) {
    validate_bwt_text(bwt_text_);
    if (bwt_text_.size() != suffix_array.size()) {
        throw std::invalid_argument("FM-index 构建失败：BWT 与 SA 长度不一致");
    }

    alphabet_to_rank_.fill(-1);
    std::array<std::uint32_t, 256> counts{};
    for (unsigned char ch : bwt_text_) {
        ++counts[ch];
    }

    // C 表记录“严格小于某字符的字符总数”，因此能直接给 backward search 提供首列区间边界。
    std::uint32_t running = 0;
    for (std::size_t i = 0; i < counts.size(); ++i) {
        c_table_[i] = running;
        if (counts[i] != 0) {
            alphabet_to_rank_[i] = static_cast<std::int16_t>(alphabet_.size());
            alphabet_.push_back(static_cast<char>(i));
        }
        running += counts[i];
    }

    const std::size_t sample_count = bwt_text_.size() / metadata_.occ_sample_interval + 1;
    occ_samples_.assign(sample_count * alphabet_.size(), 0);
    std::vector<std::uint32_t> prefix_counts(alphabet_.size(), 0);

    // Occ Sample 保存采样点之前的前缀计数；任意 Occ(ch, i) 从最近采样点向右扫描补齐。
    for (std::uint32_t pos = 0; pos < bwt_text_.size(); ++pos) {
        if (pos % metadata_.occ_sample_interval == 0) {
            const std::uint32_t sample_id = pos / metadata_.occ_sample_interval;
            std::copy(prefix_counts.begin(),
                      prefix_counts.end(),
                      occ_samples_.begin() + sample_id * alphabet_.size());
        }
        ++prefix_counts[alphabet_index(bwt_text_[pos])];
    }
    if (bwt_text_.size() % metadata_.occ_sample_interval == 0) {
        const std::uint32_t sample_id = static_cast<std::uint32_t>(bwt_text_.size() / metadata_.occ_sample_interval);
        std::copy(prefix_counts.begin(),
                  prefix_counts.end(),
                  occ_samples_.begin() + sample_id * alphabet_.size());
    }

    sa_samples_.assign(bwt_text_.size(), kMissingSaSample);
    for (std::uint32_t row = 0; row < suffix_array.size(); ++row) {
        if (suffix_array[row] >= bwt_text_.size()) {
            throw std::invalid_argument("FM-index 构建失败：SA 包含越界位置");
        }
        if (row % metadata_.sa_sample_interval == 0) {
            sa_samples_[row] = suffix_array[row];
        }
    }
}

FmIndex::FmIndex(FmIndexMetadata metadata,
                 std::string bwt_text,
                 std::vector<char> alphabet,
                 std::array<std::uint32_t, 256> c_table,
                 std::vector<std::uint32_t> occ_samples,
                 std::vector<std::uint32_t> sa_samples)
    : metadata_(metadata),
      bwt_text_(std::move(bwt_text)),
      alphabet_(std::move(alphabet)),
      c_table_(c_table),
      occ_samples_(std::move(occ_samples)),
      sa_samples_(std::move(sa_samples)) {
    metadata_.occ_sample_interval = checked_interval(metadata_.occ_sample_interval, "Occ 采样间隔");
    metadata_.sa_sample_interval = checked_interval(metadata_.sa_sample_interval, "SA 采样间隔");
    validate_bwt_text(bwt_text_);
    if (metadata_.indexed_length != bwt_text_.size() || metadata_.genome_length + 1 != metadata_.indexed_length) {
        throw std::invalid_argument("FM-index 加载失败：长度元数据不一致");
    }
    const std::size_t expected_occ_samples =
        (metadata_.indexed_length / metadata_.occ_sample_interval + 1) * alphabet_.size();
    if (occ_samples_.size() != expected_occ_samples || sa_samples_.size() != metadata_.indexed_length) {
        throw std::invalid_argument("FM-index 加载失败：采样数组长度不一致");
    }

    alphabet_to_rank_.fill(-1);
    for (std::size_t i = 0; i < alphabet_.size(); ++i) {
        const auto ch = static_cast<unsigned char>(alphabet_[i]);
        if (alphabet_to_rank_[ch] >= 0) {
            throw std::invalid_argument("FM-index 加载失败：字母表包含重复字符");
        }
        alphabet_to_rank_[ch] = static_cast<std::int16_t>(i);
    }
    if (!contains_symbol(kSentinel)) {
        throw std::invalid_argument("FM-index 加载失败：字母表缺少 Sentinel");
    }
}

bool FmIndex::contains_symbol(char symbol) const {
    return alphabet_to_rank_[static_cast<unsigned char>(symbol)] >= 0;
}

std::uint32_t FmIndex::c_value(char symbol) const {
    return c_table_[static_cast<unsigned char>(symbol)];
}

std::pair<std::uint32_t, std::uint32_t> FmIndex::symbol_range(char symbol) const {
    const std::uint32_t rank = alphabet_index(symbol);
    const std::uint32_t low = c_value(symbol);
    if (rank + 1 < alphabet_.size()) {
        return {low, c_value(alphabet_[rank + 1])};
    }
    return {low, metadata_.indexed_length};
}

std::uint32_t FmIndex::occ(char symbol, std::uint32_t prefix_length) const {
    if (prefix_length > bwt_text_.size()) {
        throw std::out_of_range("Occ 查询失败：前缀长度越界");
    }
    const std::uint32_t rank = alphabet_index(symbol);
    const std::uint32_t sample_id = prefix_length / metadata_.occ_sample_interval;
    const std::uint32_t sample_pos = sample_id * metadata_.occ_sample_interval;
    std::uint32_t value = occ_samples_[sample_id * alphabet_.size() + rank];

    // Occ 采用半开前缀 [0, i)：扫描范围从采样点到 prefix_length，但不包含 prefix_length。
    for (std::uint32_t pos = sample_pos; pos < prefix_length; ++pos) {
        if (bwt_text_[pos] == symbol) {
            ++value;
        }
    }
    return value;
}

std::uint32_t FmIndex::lf(std::uint32_t row) const {
    if (row >= bwt_text_.size()) {
        throw std::out_of_range("LF Mapping 失败：row 越界");
    }
    const char symbol = bwt_text_[row];
    return c_value(symbol) + occ(symbol, row);
}

std::pair<std::uint32_t, std::uint32_t> FmIndex::backward_interval(const std::string& query) const {
    const std::string normalized = normalize_dna_query(query);
    std::uint32_t low = 0;
    std::uint32_t high = metadata_.indexed_length;

    // Backward search 从模式串末尾向前收缩 BWT 半开区间 [low, high)，每一步都沿用 Occ 的 [0, i) 语义。
    for (std::size_t i = normalized.size(); i > 0; --i) {
        const char symbol = normalized[i - 1];
        if (!contains_symbol(symbol)) {
            return {0, 0};
        }
        low = c_value(symbol) + occ(symbol, low);
        high = c_value(symbol) + occ(symbol, high);
        if (low >= high) {
            return {0, 0};
        }
    }
    return {low, high};
}

std::vector<std::uint32_t> FmIndex::search(const std::string& query) const {
    const auto interval = backward_interval(query);
    std::vector<std::uint32_t> positions;

    for (std::uint32_t row = interval.first; row < interval.second; ++row) {
        const std::uint32_t pos = locate_row(row);
        if (pos < metadata_.genome_length) {
            positions.push_back(pos);
        }
    }
    std::sort(positions.begin(), positions.end());
    return positions;
}

bool FmIndex::has_sa_sample(std::uint32_t row) const {
    if (row >= sa_samples_.size()) {
        throw std::out_of_range("SA Sample 查询失败：row 越界");
    }
    return sa_samples_[row] != kMissingSaSample;
}

std::uint32_t FmIndex::sa_sample(std::uint32_t row) const {
    if (!has_sa_sample(row)) {
        throw std::out_of_range("SA Sample 查询失败：该 row 未采样");
    }
    return sa_samples_[row];
}

std::uint32_t FmIndex::locate_row(std::uint32_t row) const {
    if (row >= bwt_text_.size()) {
        throw std::out_of_range("位置恢复失败：row 越界");
    }

    std::uint32_t steps = 0;
    std::uint32_t current = row;
    // 对唯一 Sentinel 的 BWT，LF 是一个覆盖所有 row 的置换环；沿 LF 前进最终会遇到某个已采样 SA row。
    while (!has_sa_sample(current)) {
        current = lf(current);
        ++steps;
        if (steps > metadata_.indexed_length) {
            throw std::runtime_error("位置恢复失败：未能到达 SA Sample");
        }
    }
    return (sa_sample(current) + steps) % metadata_.indexed_length;
}

std::uint32_t FmIndex::alphabet_index(char symbol) const {
    const auto rank = alphabet_to_rank_[static_cast<unsigned char>(symbol)];
    if (rank < 0) {
        throw std::invalid_argument("FM-index 查询失败：字符不在索引字母表中");
    }
    return static_cast<std::uint32_t>(rank);
}

}  // namespace bwt
