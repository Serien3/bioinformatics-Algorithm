#pragma once

#include "fm_index.hpp"

#include <string>

namespace bwt {

std::uint32_t index_format_version();
void save_index(const std::string& path, const FmIndex& index);
FmIndex load_index(const std::string& path);

}  // namespace bwt
