#include "suffix_array.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace bwt {
namespace {

bool suffix_less(const std::string& text, std::uint32_t lhs, std::uint32_t rhs) {
    const std::size_t n = text.size();
    while (lhs < n && rhs < n) {
        if (text[lhs] != text[rhs]) {
            return static_cast<unsigned char>(text[lhs]) < static_cast<unsigned char>(text[rhs]);
        }
        ++lhs;
        ++rhs;
    }
    return lhs == n && rhs != n;
}

}  // namespace

SuffixArray build_suffix_array_direct(const std::string& indexed_text) {
    if (indexed_text.empty()) {
        throw std::invalid_argument("直接后缀排序失败：Indexed Text 不能为空");
    }
    if (indexed_text.size() > static_cast<std::size_t>(UINT32_MAX)) {
        throw std::invalid_argument("直接后缀排序失败：文本过长");
    }

    SuffixArray sa(indexed_text.size());
    std::iota(sa.begin(), sa.end(), 0);

    // 直接路径只排序后缀起点，不复制后缀字符串；比较器按需逐字符比较，适合小规模实验验证。
    std::sort(sa.begin(), sa.end(), [&](std::uint32_t lhs, std::uint32_t rhs) {
        return suffix_less(indexed_text, lhs, rhs);
    });
    return sa;
}

SuffixArray build_suffix_array_doubling(const std::string& indexed_text) {
    if (indexed_text.empty()) {
        throw std::invalid_argument("高性能 SA 构建失败：Indexed Text 不能为空");
    }
    const std::size_t n = indexed_text.size();
    if (n > static_cast<std::size_t>(UINT32_MAX)) {
        throw std::invalid_argument("高性能 SA 构建失败：文本过长");
    }

    SuffixArray sa(n);
    SuffixArray shifted(n);
    std::vector<std::uint32_t> rank(n);
    std::vector<std::uint32_t> next_rank(n);
    std::vector<std::uint32_t> count(std::max<std::size_t>(256, n), 0);

    for (unsigned char ch : indexed_text) {
        ++count[ch];
    }
    for (std::size_t i = 1; i < 256; ++i) {
        count[i] += count[i - 1];
    }
    for (std::size_t i = n; i > 0; --i) {
        const auto ch = static_cast<unsigned char>(indexed_text[i - 1]);
        sa[--count[ch]] = static_cast<std::uint32_t>(i - 1);
    }

    std::uint32_t classes = 1;
    rank[sa[0]] = 0;
    for (std::size_t i = 1; i < n; ++i) {
        if (indexed_text[sa[i]] != indexed_text[sa[i - 1]]) {
            ++classes;
        }
        rank[sa[i]] = classes - 1;
    }

    // 倍增算法把后缀前 2^h 个字符的顺序扩展到 2^(h+1)。
    // 这里利用唯一 Sentinel 把问题转化为循环位移排序；每轮仅按 rank 做计数排序，避免 std::sort 的比较开销。
    for (std::size_t length = 1; length < n && classes < n; length <<= 1) {
        for (std::size_t i = 0; i < n; ++i) {
            shifted[i] = (sa[i] + n - length) % n;
        }

        std::fill(count.begin(), count.begin() + classes, 0);
        for (std::size_t i = 0; i < n; ++i) {
            ++count[rank[shifted[i]]];
        }
        for (std::uint32_t i = 1; i < classes; ++i) {
            count[i] += count[i - 1];
        }
        for (std::size_t i = n; i > 0; --i) {
            const std::uint32_t pos = shifted[i - 1];
            sa[--count[rank[pos]]] = pos;
        }

        next_rank[sa[0]] = 0;
        std::uint32_t next_classes = 1;
        for (std::size_t i = 1; i < n; ++i) {
            const std::uint32_t curr = sa[i];
            const std::uint32_t prev = sa[i - 1];
            const auto curr_pair = std::make_pair(rank[curr], rank[(curr + length) % n]);
            const auto prev_pair = std::make_pair(rank[prev], rank[(prev + length) % n]);
            if (curr_pair != prev_pair) {
                ++next_classes;
            }
            next_rank[curr] = next_classes - 1;
        }
        rank.swap(next_rank);
        classes = next_classes;
    }

    return sa;
}

bool is_valid_suffix_array(const std::string& indexed_text, const SuffixArray& suffix_array) {
    if (indexed_text.size() != suffix_array.size()) {
        return false;
    }
    std::vector<bool> seen(indexed_text.size(), false);
    for (std::uint32_t pos : suffix_array) {
        if (pos >= indexed_text.size() || seen[pos]) {
            return false;
        }
        seen[pos] = true;
    }
    for (std::size_t i = 1; i < suffix_array.size(); ++i) {
        if (suffix_less(indexed_text, suffix_array[i], suffix_array[i - 1])) {
            return false;
        }
    }
    return true;
}

}  // namespace bwt
