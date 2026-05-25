#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace bwt {

std::string build_bwt(const std::string& indexed_text, const std::vector<std::uint32_t>& suffix_array);
std::string reconstruct_text(const std::string& bwt_text);

}  // namespace bwt
