#include "indexed_text.hpp"

#include <stdexcept>

namespace bwt {

std::string make_indexed_text(const std::string& genome_sequence) {
    if (genome_sequence.empty()) {
        throw std::invalid_argument("Indexed Text 构建失败：Genome Sequence 不能为空");
    }
    if (genome_sequence.find(kSentinel) != std::string::npos) {
        throw std::invalid_argument("Indexed Text 构建失败：Genome Sequence 含 Sentinel");
    }

    // Sentinel 是唯一终止符，字节值小于所有合法 DNA 字符，保证后缀排序有严格的文本边界。
    std::string indexed = genome_sequence;
    indexed.push_back(kSentinel);
    return indexed;
}

bool is_sentinel_ordered_text(const std::string& indexed_text) {
    if (indexed_text.empty() || indexed_text.back() != kSentinel) {
        return false;
    }
    for (std::size_t i = 0; i + 1 < indexed_text.size(); ++i) {
        if (indexed_text[i] == kSentinel || indexed_text[i] < kSentinel) {
            return false;
        }
    }
    return true;
}

std::string printable_text(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (char ch : text) {
        out += (ch == kSentinel) ? '$' : ch;
    }
    return out;
}

}  // namespace bwt
