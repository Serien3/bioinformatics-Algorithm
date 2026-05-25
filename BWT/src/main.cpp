#include "bwt.hpp"
#include "fasta.hpp"
#include "fm_index.hpp"
#include "index_io.hpp"
#include "indexed_text.hpp"
#include "suffix_array.hpp"

#include <algorithm>
#include <cstdint>
#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

void print_usage(std::ostream& os) {
    os << "Usage:\n"
       << "  bwt_index help\n"
       << "  bwt_index build <input.fna> <output.bwti> [--direct] [--occ-interval N] [--sa-interval N]\n"
       << "  bwt_index search <index.bwti> <query>\n"
       << "  bwt_index verify <input.fna> <index.bwti> <query>\n"
       << "  bwt_index dump <index.bwti> [--check-reconstruct]\n";
}

std::uint32_t parse_u32(const std::string& text, const std::string& name) {
    std::size_t used = 0;
    unsigned long value = 0;
    try {
        value = std::stoul(text, &used, 10);
    } catch (const std::exception&) {
        throw std::invalid_argument(name + " 必须是正整数");
    }
    if (used != text.size() || value == 0 || value > UINT32_MAX) {
        throw std::invalid_argument(name + " 必须是正整数");
    }
    return static_cast<std::uint32_t>(value);
}

std::vector<std::uint32_t> direct_scan(const std::string& genome, const std::string& query) {
    const std::string normalized = bwt::normalize_dna_query(query);
    std::vector<std::uint32_t> result;
    if (normalized.size() > genome.size()) {
        return result;
    }
    for (std::size_t pos = 0; pos + normalized.size() <= genome.size(); ++pos) {
        if (genome.compare(pos, normalized.size(), normalized) == 0) {
            result.push_back(static_cast<std::uint32_t>(pos));
        }
    }
    return result;
}

void print_positions(const std::vector<std::uint32_t>& positions) {
    for (std::uint32_t pos : positions) {
        std::cout << pos << "\n";
    }
}

std::string printable_alphabet(const std::vector<char>& alphabet) {
    std::string text(alphabet.begin(), alphabet.end());
    return bwt::printable_text(text);
}

int command_build(int argc, char** argv) {
    if (argc < 4) {
        throw std::invalid_argument("build 需要输入 FASTA 和输出索引路径");
    }
    const std::string path = argv[2];
    const std::string output_path = argv[3];
    bool direct = false;
    std::uint32_t occ_interval = bwt::kDefaultOccSampleInterval;
    std::uint32_t sa_interval = bwt::kDefaultSaSampleInterval;
    for (int i = 4; i < argc; ++i) {
        const std::string opt = argv[i];
        if (opt == "--direct") {
            direct = true;
        } else if (opt == "--occ-interval") {
            if (++i >= argc) {
                throw std::invalid_argument("--occ-interval 缺少数值");
            }
            occ_interval = parse_u32(argv[i], "Occ 采样间隔");
        } else if (opt == "--sa-interval") {
            if (++i >= argc) {
                throw std::invalid_argument("--sa-interval 缺少数值");
            }
            sa_interval = parse_u32(argv[i], "SA 采样间隔");
        } else {
            throw std::invalid_argument("build 未知参数：" + opt);
        }
    }

    const auto record = bwt::load_single_fasta(path);
    const auto indexed = bwt::make_indexed_text(record.sequence);
    const auto sa = direct ? bwt::build_suffix_array_direct(indexed) : bwt::build_suffix_array_doubling(indexed);
    const auto bwt_text = bwt::build_bwt(indexed, sa);
    const bwt::FmIndex index(bwt_text, sa, occ_interval, sa_interval);
    bwt::save_index(output_path, index);

    std::cout << "index_path\t" << output_path << "\n"
              << "header\t" << record.header << "\n"
              << "genome_length\t" << record.sequence.size() << "\n"
              << "indexed_length\t" << indexed.size() << "\n"
              << "sa_algorithm\t" << (direct ? "direct" : "doubling") << "\n"
              << "occ_sample_interval\t" << occ_interval << "\n"
              << "sa_sample_interval\t" << sa_interval << "\n"
              << "bwt_length\t" << bwt_text.size() << "\n";
    return 0;
}

int command_search(int argc, char** argv) {
    if (argc != 4) {
        throw std::invalid_argument("search 需要索引路径和查询序列");
    }
    const auto index = bwt::load_index(argv[2]);
    print_positions(index.search(argv[3]));
    return 0;
}

int command_verify(int argc, char** argv) {
    if (argc != 5) {
        throw std::invalid_argument("verify 需要输入 FASTA、索引路径和查询序列");
    }
    const auto record = bwt::load_single_fasta(argv[2]);
    const auto index = bwt::load_index(argv[3]);
    const auto indexed_positions = index.search(argv[4]);
    const auto scanned_positions = direct_scan(record.sequence, argv[4]);

    const bool ok = indexed_positions == scanned_positions;
    std::cout << "verification\t" << (ok ? "ok" : "mismatch") << "\n"
              << "index_count\t" << indexed_positions.size() << "\n"
              << "direct_count\t" << scanned_positions.size() << "\n";
    if (!ok) {
        std::cout << "index_positions";
        for (std::uint32_t pos : indexed_positions) {
            std::cout << "\t" << pos;
        }
        std::cout << "\ndirect_positions";
        for (std::uint32_t pos : scanned_positions) {
            std::cout << "\t" << pos;
        }
        std::cout << "\n";
        return 2;
    }
    return 0;
}

int command_dump(int argc, char** argv) {
    if (argc < 3) {
        throw std::invalid_argument("dump 缺少索引路径");
    }
    const std::string path = argv[2];
    bool check_reconstruct = false;
    for (int i = 3; i < argc; ++i) {
        const std::string opt = argv[i];
        if (opt == "--check-reconstruct") {
            check_reconstruct = true;
        } else {
            throw std::invalid_argument("dump 未知参数：" + opt);
        }
    }

    const auto index = bwt::load_index(path);
    const auto& metadata = index.metadata();

    std::cout << "format_version\t" << bwt::index_format_version() << "\n"
              << "genome_length\t" << metadata.genome_length << "\n"
              << "indexed_length\t" << metadata.indexed_length << "\n"
              << "alphabet\t" << printable_alphabet(index.alphabet()) << "\n"
              << "occ_sample_interval\t" << metadata.occ_sample_interval << "\n"
              << "sa_sample_interval\t" << metadata.sa_sample_interval << "\n"
              << "bwt_length\t" << index.bwt_text().size() << "\n"
              << "occ_sample_values\t" << index.occ_samples().size() << "\n"
              << "sa_sample_rows\t" << index.sa_samples().size() << "\n";

    if (check_reconstruct) {
        const auto reconstructed = bwt::reconstruct_text(index.bwt_text());
        const bool ok = reconstructed.size() == metadata.indexed_length && reconstructed.back() == bwt::kSentinel;
        std::cout << "reconstruction_ok\t" << (ok ? "yes" : "no") << "\n";
        if (!ok) {
            return 2;
        }
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 2) {
            print_usage(std::cerr);
            std::cerr << "error: 缺少子命令\n";
            return 1;
        }

        const std::string command = argv[1];
        if (command == "help" || command == "--help" || command == "-h") {
            print_usage(std::cout);
            return 0;
        }
        if (command == "build") {
            return command_build(argc, argv);
        }
        if (command == "search") {
            return command_search(argc, argv);
        }
        if (command == "verify") {
            return command_verify(argc, argv);
        }
        if (command == "dump") {
            return command_dump(argc, argv);
        }

        print_usage(std::cerr);
        std::cerr << "error: 未知子命令：" << command << "\n";
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << "error: " << ex.what() << "\n";
        return 1;
    }
}
