#include "bwt.hpp"

#include "indexed_text.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace bwt {

std::string build_bwt(const std::string& indexed_text, const std::vector<std::uint32_t>& suffix_array) {
    if (indexed_text.empty() || indexed_text.size() != suffix_array.size()) {
        throw std::invalid_argument("BWT 构建失败：Indexed Text 与 SA 长度不一致");
    }

    std::string result;
    result.resize(indexed_text.size());

    // BWT 矩阵的每一行是一个后缀对应的循环位移；该行的 BWT 字符是后缀起点前一个字符。
    // 当后缀从 0 开始时，前驱字符按 Sentinel-backed text 的循环边界取最后一个 Sentinel。
    const std::size_t n = indexed_text.size();
    for (std::size_t row = 0; row < suffix_array.size(); ++row) {
        const std::size_t suffix_pos = suffix_array[row];
        if (suffix_pos >= n) {
            throw std::invalid_argument("BWT 构建失败：SA 包含越界位置");
        }
        result[row] = indexed_text[(suffix_pos + n - 1) % n];
    }
    return result;
}

std::string reconstruct_text(const std::string& bwt_text) {
    if (bwt_text.empty()) {
        throw std::invalid_argument("BWT 重构失败：BWT 不能为空");
    }
    if (std::count(bwt_text.begin(), bwt_text.end(), kSentinel) != 1) {
        throw std::invalid_argument("BWT 重构失败：BWT 必须包含唯一 Sentinel");
    }

    const std::size_t n = bwt_text.size();
    std::array<std::uint32_t, 256> counts{};
    for (unsigned char ch : bwt_text) {
        ++counts[ch];
    }

    std::array<std::uint32_t, 256> first{};
    std::uint32_t running = 0;
    for (std::size_t i = 0; i < first.size(); ++i) {
        first[i] = running;
        running += counts[i];
    }

    std::vector<std::uint32_t> lf(n);
    std::array<std::uint32_t, 256> seen{};
    std::size_t sentinel_row = 0;
    for (std::size_t row = 0; row < n; ++row) {
        const auto ch = static_cast<unsigned char>(bwt_text[row]);
        lf[row] = first[ch] + seen[ch]++;
        if (bwt_text[row] == kSentinel) {
            sentinel_row = row;
        }
    }

    std::string reversed;
    reversed.reserve(n);
    std::size_t row = sentinel_row;

    // 从 Sentinel 所在行反复执行 LF，会按逆序访问原文字符；最后再整体反转得到 Indexed Text。
    for (std::size_t step = 0; step < n; ++step) {
        const char ch = bwt_text[row];
        reversed.push_back(ch);
        row = lf[row];
    }

    std::reverse(reversed.begin(), reversed.end());
    return reversed;
}

}  // namespace bwt
