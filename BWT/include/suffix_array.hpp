#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace bwt {

using SuffixArray = std::vector<std::uint32_t>;

SuffixArray build_suffix_array_direct(const std::string& indexed_text);
SuffixArray build_suffix_array_doubling(const std::string& indexed_text);
bool is_valid_suffix_array(const std::string& indexed_text, const SuffixArray& suffix_array);

}  // namespace bwt
