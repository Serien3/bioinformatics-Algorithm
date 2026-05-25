#pragma once

#include <string>

namespace bwt {

constexpr char kSentinel = '\x01';

std::string make_indexed_text(const std::string& genome_sequence);
bool is_sentinel_ordered_text(const std::string& indexed_text);
std::string printable_text(const std::string& text);

}  // namespace bwt
