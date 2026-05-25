#include "index_io.hpp"

#include <array>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace bwt {
namespace {

constexpr std::array<char, 8> kMagic = {'B', 'W', 'T', 'I', 'D', 'X', '1', '\0'};
constexpr std::uint32_t kFormatVersion = 1;

template <typename T>
void write_pod(std::ostream& out, const T& value, const std::string& field) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(T));
    if (!out) {
        throw std::runtime_error("索引写入失败：" + field);
    }
}

template <typename T>
T read_pod(std::istream& in, const std::string& field) {
    T value{};
    in.read(reinterpret_cast<char*>(&value), sizeof(T));
    if (!in) {
        throw std::runtime_error("索引读取失败：" + field);
    }
    return value;
}

void write_bytes(std::ostream& out, const char* data, std::size_t size, const std::string& field) {
    out.write(data, static_cast<std::streamsize>(size));
    if (!out) {
        throw std::runtime_error("索引写入失败：" + field);
    }
}

void read_bytes(std::istream& in, char* data, std::size_t size, const std::string& field) {
    in.read(data, static_cast<std::streamsize>(size));
    if (!in) {
        throw std::runtime_error("索引读取失败：" + field);
    }
}

}  // namespace

std::uint32_t index_format_version() {
    return kFormatVersion;
}

void save_index(const std::string& path, const FmIndex& index) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("无法创建索引文件：" + path);
    }

    const auto& metadata = index.metadata();
    const std::uint32_t alphabet_size = static_cast<std::uint32_t>(index.alphabet().size());
    const std::uint32_t bwt_size = static_cast<std::uint32_t>(index.bwt_text().size());
    const std::uint32_t occ_size = static_cast<std::uint32_t>(index.occ_samples().size());
    const std::uint32_t sa_size = static_cast<std::uint32_t>(index.sa_samples().size());

    // 文件头先写 magic/version，再写足以验证兼容性的长度和采样参数；原始 Genome Sequence 不写入文件。
    write_bytes(out, kMagic.data(), kMagic.size(), "magic");
    write_pod(out, kFormatVersion, "version");
    write_pod(out, metadata.occ_sample_interval, "occ_sample_interval");
    write_pod(out, metadata.sa_sample_interval, "sa_sample_interval");
    write_pod(out, metadata.indexed_length, "indexed_length");
    write_pod(out, metadata.genome_length, "genome_length");
    write_pod(out, alphabet_size, "alphabet_size");
    write_pod(out, bwt_size, "bwt_size");
    write_pod(out, occ_size, "occ_sample_size");
    write_pod(out, sa_size, "sa_sample_size");

    write_bytes(out, index.bwt_text().data(), index.bwt_text().size(), "bwt");
    write_bytes(out, index.alphabet().data(), index.alphabet().size(), "alphabet");
    for (std::uint32_t value : index.c_table()) {
        write_pod(out, value, "c_table");
    }
    for (std::uint32_t value : index.occ_samples()) {
        write_pod(out, value, "occ_samples");
    }
    for (std::uint32_t value : index.sa_samples()) {
        write_pod(out, value, "sa_samples");
    }
}

FmIndex load_index(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("无法打开索引文件：" + path);
    }

    std::array<char, kMagic.size()> magic{};
    read_bytes(in, magic.data(), magic.size(), "magic");
    if (magic != kMagic) {
        throw std::runtime_error("索引格式错误：magic 不匹配");
    }

    const std::uint32_t version = read_pod<std::uint32_t>(in, "version");
    if (version != kFormatVersion) {
        throw std::runtime_error("索引格式错误：不支持的版本");
    }

    FmIndexMetadata metadata;
    metadata.occ_sample_interval = read_pod<std::uint32_t>(in, "occ_sample_interval");
    metadata.sa_sample_interval = read_pod<std::uint32_t>(in, "sa_sample_interval");
    metadata.indexed_length = read_pod<std::uint32_t>(in, "indexed_length");
    metadata.genome_length = read_pod<std::uint32_t>(in, "genome_length");
    const std::uint32_t alphabet_size = read_pod<std::uint32_t>(in, "alphabet_size");
    const std::uint32_t bwt_size = read_pod<std::uint32_t>(in, "bwt_size");
    const std::uint32_t occ_size = read_pod<std::uint32_t>(in, "occ_sample_size");
    const std::uint32_t sa_size = read_pod<std::uint32_t>(in, "sa_sample_size");

    std::string bwt_text(bwt_size, '\0');
    std::vector<char> alphabet(alphabet_size);
    std::array<std::uint32_t, 256> c_table{};
    std::vector<std::uint32_t> occ_samples(occ_size);
    std::vector<std::uint32_t> sa_samples(sa_size);

    read_bytes(in, bwt_text.data(), bwt_text.size(), "bwt");
    read_bytes(in, alphabet.data(), alphabet.size(), "alphabet");
    for (auto& value : c_table) {
        value = read_pod<std::uint32_t>(in, "c_table");
    }
    for (auto& value : occ_samples) {
        value = read_pod<std::uint32_t>(in, "occ_samples");
    }
    for (auto& value : sa_samples) {
        value = read_pod<std::uint32_t>(in, "sa_samples");
    }

    return FmIndex(metadata, std::move(bwt_text), std::move(alphabet), c_table, std::move(occ_samples), std::move(sa_samples));
}

}  // namespace bwt
