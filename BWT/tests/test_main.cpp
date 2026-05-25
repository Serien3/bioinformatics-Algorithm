#include "bwt.hpp"
#include "fasta.hpp"
#include "fm_index.hpp"
#include "index_io.hpp"
#include "indexed_text.hpp"
#include "suffix_array.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int failures = 0;

#define CHECK(expr)                                                                                 \
    do {                                                                                             \
        if (!(expr)) {                                                                               \
            std::cerr << "CHECK failed at " << __FILE__ << ":" << __LINE__ << ": " #expr << "\n"; \
            ++failures;                                                                              \
        }                                                                                            \
    } while (false)

#define CHECK_EQ(lhs, rhs)                                                                            \
    do {                                                                                              \
        const auto lhs_value = (lhs);                                                                 \
        const auto rhs_value = (rhs);                                                                 \
        if (!(lhs_value == rhs_value)) {                                                              \
            std::cerr << "CHECK_EQ failed at " << __FILE__ << ":" << __LINE__ << ": " #lhs          \
                      << " != " #rhs << "\n";                                                       \
            ++failures;                                                                               \
        }                                                                                             \
    } while (false)

std::string temp_file(const std::string& name, const std::string& content) {
    const std::string path = "/tmp/bwt_test_" + name;
    std::ofstream out(path);
    out << content;
    return path;
}

std::string temp_binary_file(const std::string& name, const std::string& content) {
    const std::string path = "/tmp/bwt_test_" + name;
    std::ofstream out(path, std::ios::binary);
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    return path;
}

template <typename Fn>
void expect_throw(Fn fn, const std::string& message_part) {
    try {
        fn();
        std::cerr << "expected exception containing: " << message_part << "\n";
        ++failures;
    } catch (const std::exception& ex) {
        const std::string msg = ex.what();
        if (msg.find(message_part) == std::string::npos) {
            std::cerr << "unexpected exception: " << msg << "\n";
            ++failures;
        }
    }
}

std::vector<std::uint32_t> expected_banana_sa() {
    return {6, 5, 3, 1, 0, 4, 2};
}

void test_smoke_framework() {
    CHECK_EQ(1 + 1, 2);
}

void test_fasta_parser() {
    const auto path = temp_file("valid.fna", ">seq1\nacgt\nnry\n");
    const auto record = bwt::load_single_fasta(path);
    CHECK_EQ(record.header, std::string("seq1"));
    CHECK_EQ(record.sequence, std::string("ACGTNRY"));

    const auto n_path = temp_file("iupac.fna", ">seq\nBDHVKMSWUT\n");
    CHECK_EQ(bwt::load_single_fasta(n_path).sequence, std::string("BDHVKMSWUT"));

    const auto multi_path = temp_file("multi.fna", ">a\nAC\n>b\nGT\n");
    expect_throw([&] { bwt::load_single_fasta(multi_path); }, "多记录");

    const auto bad_path = temp_file("bad.fna", ">a\nACX\n");
    expect_throw([&] { bwt::load_single_fasta(bad_path); }, "非法 DNA 字符");
}

void test_indexed_text_and_direct_sa() {
    const auto indexed = bwt::make_indexed_text("BANANA");
    CHECK_EQ(bwt::printable_text(indexed), std::string("BANANA$"));
    CHECK(bwt::is_sentinel_ordered_text(indexed));

    const auto sa = bwt::build_suffix_array_direct(indexed);
    CHECK_EQ(sa, expected_banana_sa());
    CHECK(bwt::is_valid_suffix_array(indexed, sa));
}

void test_doubling_sa() {
    const std::vector<std::string> examples = {"A", "AAAA", "BANANA", "GATTACA", "ACGTNACGT", "NNNNAC"};
    for (const auto& genome : examples) {
        const auto indexed = bwt::make_indexed_text(genome);
        CHECK_EQ(bwt::build_suffix_array_doubling(indexed), bwt::build_suffix_array_direct(indexed));
        CHECK(bwt::is_valid_suffix_array(indexed, bwt::build_suffix_array_doubling(indexed)));
    }

    std::mt19937 rng(7);
    const std::string alphabet = "ACGTN";
    for (int trial = 0; trial < 100; ++trial) {
        const int len = 1 + static_cast<int>(rng() % 40);
        std::string genome;
        for (int i = 0; i < len; ++i) {
            genome.push_back(alphabet[rng() % alphabet.size()]);
        }
        const auto indexed = bwt::make_indexed_text(genome);
        CHECK_EQ(bwt::build_suffix_array_doubling(indexed), bwt::build_suffix_array_direct(indexed));
    }
}

void check_bwt_roundtrip(const std::string& genome, const std::string& expected_printable_bwt = "") {
    const auto indexed = bwt::make_indexed_text(genome);
    const auto sa = bwt::build_suffix_array_doubling(indexed);
    const auto bwt_text = bwt::build_bwt(indexed, sa);
    if (!expected_printable_bwt.empty()) {
        CHECK_EQ(bwt::printable_text(bwt_text), expected_printable_bwt);
    }
    CHECK_EQ(bwt::reconstruct_text(bwt_text), indexed);
}

void test_bwt_and_reconstruction() {
    check_bwt_roundtrip("BANANA", "ANNB$AA");
    check_bwt_roundtrip("AAAA", "AAAA$");
    check_bwt_roundtrip("GATTACA");
    check_bwt_roundtrip("ACGTNACGT");
    check_bwt_roundtrip("A", "A$");
}

std::uint32_t naive_occ(const std::string& text, char symbol, std::uint32_t prefix_length) {
    return static_cast<std::uint32_t>(std::count(text.begin(), text.begin() + prefix_length, symbol));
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

bwt::FmIndex build_search_index(const std::string& genome,
                                std::uint32_t occ_interval = 3,
                                std::uint32_t sa_interval = 2) {
    const auto indexed = bwt::make_indexed_text(genome);
    const auto sa = bwt::build_suffix_array_doubling(indexed);
    const auto bwt_text = bwt::build_bwt(indexed, sa);
    return bwt::FmIndex(bwt_text, sa, occ_interval, sa_interval);
}

void test_fm_index_samples() {
    const auto indexed = bwt::make_indexed_text("BANANA");
    const auto sa = bwt::build_suffix_array_doubling(indexed);
    const auto bwt_text = bwt::build_bwt(indexed, sa);
    bwt::FmIndex index(bwt_text, sa);

    CHECK_EQ(index.metadata().occ_sample_interval, bwt::kDefaultOccSampleInterval);
    CHECK_EQ(index.metadata().sa_sample_interval, bwt::kDefaultSaSampleInterval);
    CHECK_EQ(index.metadata().indexed_length, bwt_text.size());
    CHECK_EQ(index.metadata().genome_length, bwt_text.size() - 1);
    CHECK_EQ(bwt::printable_text(bwt_text), std::string("ANNB$AA"));

    CHECK_EQ(index.c_value(bwt::kSentinel), 0U);
    CHECK_EQ(index.c_value('A'), 1U);
    CHECK_EQ(index.c_value('B'), 4U);
    CHECK_EQ(index.c_value('N'), 5U);
    CHECK_EQ(index.symbol_range('A'), std::make_pair(1U, 4U));
    CHECK_EQ(index.symbol_range('N'), std::make_pair(5U, 7U));

    CHECK_EQ(index.occ('A', 0), 0U);
    CHECK_EQ(index.occ('A', 1), 1U);
    CHECK_EQ(index.occ('A', static_cast<std::uint32_t>(bwt_text.size())), 3U);
    CHECK_EQ(index.occ('N', static_cast<std::uint32_t>(bwt_text.size())), 2U);

    CHECK(index.has_sa_sample(0));
    CHECK_EQ(index.sa_sample(0), 6U);
    CHECK(!index.has_sa_sample(1));

    expect_throw([&] { index.occ('Z', 0); }, "字母表");
}

void test_fm_index_custom_sampling_and_lf() {
    const auto indexed = bwt::make_indexed_text("GATTACA");
    const auto sa = bwt::build_suffix_array_doubling(indexed);
    const auto bwt_text = bwt::build_bwt(indexed, sa);
    bwt::FmIndex index(bwt_text, sa, 3, 2);

    CHECK_EQ(index.metadata().occ_sample_interval, 3U);
    CHECK_EQ(index.metadata().sa_sample_interval, 2U);

    for (char symbol : index.alphabet()) {
        for (std::uint32_t i = 0; i <= bwt_text.size(); ++i) {
            CHECK_EQ(index.occ(symbol, i), naive_occ(bwt_text, symbol, i));
        }
    }
    for (std::uint32_t row = 0; row < bwt_text.size(); ++row) {
        CHECK_EQ(index.has_sa_sample(row), row % 2 == 0);
        if (row % 2 == 0) {
            CHECK_EQ(index.sa_sample(row), sa[row]);
        }
        CHECK(index.lf(row) < bwt_text.size());
    }

    expect_throw([&] { bwt::FmIndex(bwt_text, sa, 0, 2); }, "Occ 采样间隔");
    expect_throw([&] { bwt::FmIndex(bwt_text, sa, 2, 0); }, "SA 采样间隔");
}

void test_occ_final_sample_on_exact_boundary() {
    const auto indexed = bwt::make_indexed_text("ABC");
    const auto sa = bwt::build_suffix_array_doubling(indexed);
    const auto bwt_text = bwt::build_bwt(indexed, sa);
    bwt::FmIndex index(bwt_text, sa, 4, 1);

    for (char symbol : index.alphabet()) {
        CHECK_EQ(index.occ(symbol, static_cast<std::uint32_t>(bwt_text.size())),
                 naive_occ(bwt_text, symbol, static_cast<std::uint32_t>(bwt_text.size())));
    }
}

void test_index_search_fixed_examples() {
    const std::string genome = "BANANAN";
    const auto index = build_search_index(genome);

    CHECK_EQ(index.search("ANA"), std::vector<std::uint32_t>({1, 3}));
    CHECK_EQ(index.search("BAN"), std::vector<std::uint32_t>({0}));
    CHECK_EQ(index.search("N"), std::vector<std::uint32_t>({2, 4, 6}));
    CHECK_EQ(index.search("banana"), std::vector<std::uint32_t>({0}));
    CHECK(index.search("T").empty());
    CHECK(index.search("BANANAN").size() == 1);
    CHECK(index.search("BANANAN")[0] == 0);

    expect_throw([&] { index.search(""); }, "不能为空");
    expect_throw([&] { index.search("ACX"); }, "非法 DNA 字符");
}

void test_index_search_matches_direct_scan() {
    const std::vector<std::string> genomes = {"GATTACA", "ACGTNACGT", "AAAAA", "NNNNAC", "ATATATAT"};
    const std::vector<std::string> queries = {"A", "C", "G", "T", "N", "TA", "AT", "ACA", "AAAA", "GGG"};
    for (const auto& genome : genomes) {
        const auto index = build_search_index(genome, 2, 3);
        for (const auto& query : queries) {
            CHECK_EQ(index.search(query), direct_scan(genome, query));
        }
    }

    std::mt19937 rng(11);
    const std::string alphabet = "ACGTN";
    for (int trial = 0; trial < 80; ++trial) {
        const int len = 1 + static_cast<int>(rng() % 35);
        std::string genome;
        for (int i = 0; i < len; ++i) {
            genome.push_back(alphabet[rng() % alphabet.size()]);
        }
        const auto index = build_search_index(genome, 3, 4);
        for (int q = 0; q < 12; ++q) {
            const int q_len = 1 + static_cast<int>(rng() % 8);
            std::string query;
            for (int i = 0; i < q_len; ++i) {
                query.push_back(alphabet[rng() % alphabet.size()]);
            }
            CHECK_EQ(index.search(query), direct_scan(genome, query));
        }
    }
}

void test_index_io_roundtrip_and_metadata() {
    const std::string genome = "GATTACANNGATTACA";
    const auto index = build_search_index(genome, 4, 3);
    const std::string path = "/tmp/bwt_test_roundtrip.bwti";
    bwt::save_index(path, index);

    const auto loaded = bwt::load_index(path);
    CHECK_EQ(loaded.metadata().occ_sample_interval, 4U);
    CHECK_EQ(loaded.metadata().sa_sample_interval, 3U);
    CHECK_EQ(loaded.metadata().genome_length, static_cast<std::uint32_t>(genome.size()));
    CHECK_EQ(loaded.metadata().indexed_length, static_cast<std::uint32_t>(genome.size() + 1));
    CHECK_EQ(loaded.alphabet(), index.alphabet());
    CHECK_EQ(loaded.c_table(), index.c_table());

    const std::vector<std::string> queries = {"GAT", "TACA", "NN", "A", "CCCC"};
    for (const auto& query : queries) {
        CHECK_EQ(loaded.search(query), index.search(query));
        CHECK_EQ(loaded.search(query), direct_scan(genome, query));
    }
}

void test_index_io_rejects_bad_magic_and_version() {
    const std::string bad_magic_path = temp_binary_file("bad_magic.bwti", "not-an-index");
    expect_throw([&] { bwt::load_index(bad_magic_path); }, "magic");

    const auto index = build_search_index("ACGTACGT", 2, 2);
    const std::string path = "/tmp/bwt_test_bad_version.bwti";
    bwt::save_index(path, index);

    std::fstream file(path, std::ios::binary | std::ios::in | std::ios::out);
    file.seekp(8);
    const std::uint32_t bad_version = 99;
    file.write(reinterpret_cast<const char*>(&bad_version), sizeof(bad_version));
    file.close();

    expect_throw([&] { bwt::load_index(path); }, "版本");
}

std::string run_cli(const std::string& command, int& exit_code) {
    const std::string output_path = "/tmp/bwt_cli_output.txt";
    const std::string full_command = command + " > " + output_path + " 2>&1";
    exit_code = std::system(full_command.c_str());
    std::ifstream in(output_path);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void test_cli_build_search_verify_dump_smoke() {
    const auto fasta_path = temp_file("cli.fna", ">cli\nGATTACAGATTACA\n");
    const std::string index_path = "/tmp/bwt_cli_test.bwti";

    int code = 0;
    auto output = run_cli("./build/bwt_index build " + fasta_path + " " + index_path +
                              " --occ-interval 4 --sa-interval 3",
                          code);
    CHECK_EQ(code, 0);
    CHECK(output.find("index_path") != std::string::npos);
    CHECK(output.find("occ_sample_interval\t4") != std::string::npos);

    output = run_cli("./build/bwt_index search " + index_path + " GAT", code);
    CHECK_EQ(code, 0);
    CHECK_EQ(output, std::string("0\n7\n"));

    output = run_cli("./build/bwt_index verify " + fasta_path + " " + index_path + " TACA", code);
    CHECK_EQ(code, 0);
    CHECK(output.find("verification\tok") != std::string::npos);
    CHECK(output.find("index_count\t2") != std::string::npos);

    output = run_cli("./build/bwt_index dump " + index_path + " --check-reconstruct", code);
    CHECK_EQ(code, 0);
    CHECK(output.find("format_version\t1") != std::string::npos);
    CHECK(output.find("genome_length\t14") != std::string::npos);
    CHECK(output.find("reconstruction_ok\tyes") != std::string::npos);
}

void test_cli_failure_paths() {
    int code = 0;
    auto output = run_cli("./build/bwt_index search /tmp/does_not_exist.bwti A", code);
    CHECK(code != 0);
    CHECK(output.find("无法打开索引文件") != std::string::npos);

    const auto fasta_path = temp_file("cli_bad_query.fna", ">cli\nACGT\n");
    const std::string index_path = "/tmp/bwt_cli_bad_query.bwti";
    output = run_cli("./build/bwt_index build " + fasta_path + " " + index_path, code);
    CHECK_EQ(code, 0);
    output = run_cli("./build/bwt_index search " + index_path + " AX", code);
    CHECK(code != 0);
    CHECK(output.find("非法 DNA 字符") != std::string::npos);
}

}  // namespace

int main() {
    test_smoke_framework();
    test_fasta_parser();
    test_indexed_text_and_direct_sa();
    test_doubling_sa();
    test_bwt_and_reconstruction();
    test_fm_index_samples();
    test_fm_index_custom_sampling_and_lf();
    test_occ_final_sample_on_exact_boundary();
    test_index_search_fixed_examples();
    test_index_search_matches_direct_scan();
    test_index_io_roundtrip_and_metadata();
    test_index_io_rejects_bad_magic_and_version();
    test_cli_build_search_verify_dump_smoke();
    test_cli_failure_paths();

    if (failures != 0) {
        std::cerr << failures << " test failure(s)\n";
        return EXIT_FAILURE;
    }
    std::cout << "all tests passed\n";
    return EXIT_SUCCESS;
}
