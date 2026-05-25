#pragma once

#include <string>

namespace bwt {

struct FastaRecord {
    std::string header;
    std::string sequence;
};

FastaRecord load_single_fasta(const std::string& path);
std::string normalize_dna_query(const std::string& text);

}  // namespace bwt
