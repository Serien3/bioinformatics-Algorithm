#pragma once

#include <array>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace bwt {

constexpr std::uint32_t kDefaultOccSampleInterval = 32;
constexpr std::uint32_t kDefaultSaSampleInterval = 32;
constexpr std::uint32_t kMissingSaSample = std::numeric_limits<std::uint32_t>::max();

struct FmIndexMetadata {
    std::uint32_t occ_sample_interval = kDefaultOccSampleInterval;
    std::uint32_t sa_sample_interval = kDefaultSaSampleInterval;
    std::uint32_t indexed_length = 0;
    std::uint32_t genome_length = 0;
};

class FmIndex {
public:
    FmIndex() = default;
    FmIndex(std::string bwt_text,
            const std::vector<std::uint32_t>& suffix_array,
            std::uint32_t occ_sample_interval = kDefaultOccSampleInterval,
            std::uint32_t sa_sample_interval = kDefaultSaSampleInterval);
    FmIndex(FmIndexMetadata metadata,
            std::string bwt_text,
            std::vector<char> alphabet,
            std::array<std::uint32_t, 256> c_table,
            std::vector<std::uint32_t> occ_samples,
            std::vector<std::uint32_t> sa_samples);

    const FmIndexMetadata& metadata() const { return metadata_; }
    const std::string& bwt_text() const { return bwt_text_; }
    const std::vector<char>& alphabet() const { return alphabet_; }
    const std::array<std::uint32_t, 256>& c_table() const { return c_table_; }
    const std::vector<std::uint32_t>& occ_samples() const { return occ_samples_; }
    const std::vector<std::uint32_t>& sa_samples() const { return sa_samples_; }

    bool contains_symbol(char symbol) const;
    std::uint32_t c_value(char symbol) const;
    std::pair<std::uint32_t, std::uint32_t> symbol_range(char symbol) const;
    std::uint32_t occ(char symbol, std::uint32_t prefix_length) const;
    std::uint32_t lf(std::uint32_t row) const;
    std::pair<std::uint32_t, std::uint32_t> backward_interval(const std::string& query) const;
    std::vector<std::uint32_t> search(const std::string& query) const;

    bool has_sa_sample(std::uint32_t row) const;
    std::uint32_t sa_sample(std::uint32_t row) const;
    std::uint32_t locate_row(std::uint32_t row) const;

private:
    std::uint32_t alphabet_index(char symbol) const;

    FmIndexMetadata metadata_;
    std::string bwt_text_;
    std::vector<char> alphabet_;
    std::array<std::uint32_t, 256> c_table_{};
    std::array<std::int16_t, 256> alphabet_to_rank_{};
    std::vector<std::uint32_t> occ_samples_;
    std::vector<std::uint32_t> sa_samples_;
};

}  // namespace bwt
