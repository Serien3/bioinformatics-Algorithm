#include "fasta.hpp"

#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace bwt {
namespace {

bool is_iupac_dna_symbol(char ch) {
    switch (ch) {
        case 'A':
        case 'C':
        case 'G':
        case 'T':
        case 'U':
        case 'R':
        case 'Y':
        case 'S':
        case 'W':
        case 'K':
        case 'M':
        case 'B':
        case 'D':
        case 'H':
        case 'V':
        case 'N':
            return true;
        default:
            return false;
    }
}

std::string describe_position(std::size_t line, std::size_t column) {
    std::ostringstream oss;
    oss << "line " << line << ", column " << column;
    return oss.str();
}

}  // namespace

std::string normalize_dna_query(const std::string& text) {
    if (text.empty()) {
        throw std::invalid_argument("DNA 序列不能为空");
    }

    std::string normalized;
    normalized.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(text[i])));
        if (!is_iupac_dna_symbol(upper)) {
            std::ostringstream oss;
            oss << "非法 DNA 字符 '" << text[i] << "' at offset " << i;
            throw std::invalid_argument(oss.str());
        }
        normalized.push_back(upper);
    }
    return normalized;
}

FastaRecord load_single_fasta(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("无法打开 FASTA 文件：" + path);
    }

    FastaRecord record;
    bool saw_header = false;
    std::string line;
    std::size_t line_no = 0;

    while (std::getline(input, line)) {
        ++line_no;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        if (line[0] == '>') {
            if (saw_header) {
                throw std::invalid_argument("拒绝多记录 FASTA：在 " + describe_position(line_no, 1) + " 遇到第二个 header");
            }
            saw_header = true;
            record.header = line.substr(1);
            continue;
        }
        if (!saw_header) {
            throw std::invalid_argument("FASTA 格式错误：第一条非空行必须是 header");
        }

        // 序列行只保留 IUPAC DNA 符号，并统一为大写；N 等退化符号按普通字符精确匹配。
        for (std::size_t col = 0; col < line.size(); ++col) {
            const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(line[col])));
            if (!is_iupac_dna_symbol(upper)) {
                std::ostringstream oss;
                oss << "非法 DNA 字符 '" << line[col] << "' at " << describe_position(line_no, col + 1);
                throw std::invalid_argument(oss.str());
            }
            record.sequence.push_back(upper);
        }
    }

    if (!saw_header) {
        throw std::invalid_argument("FASTA 格式错误：缺少 header");
    }
    if (record.sequence.empty()) {
        throw std::invalid_argument("FASTA 格式错误：序列为空");
    }

    return record;
}

}  // namespace bwt
