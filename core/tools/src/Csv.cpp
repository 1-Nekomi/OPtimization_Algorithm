/**
 * @file Csv.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/6
 * @brief Csv接口的实现
 */

#include "opt/Csv.h"

#include <cassert>
#include <cstdio>
#include <stdexcept>

namespace opt{

std::string format_real(Real value){
    char buffer[64];
    const int n = std::snprintf(buffer, sizeof buffer, "%.17g", value);
    if (n < 0 || static_cast<std::size_t>(n) >= sizeof buffer){
        throw std::runtime_error("format_real: formatting failed");
    }
    return std::string(buffer, static_cast<std::size_t>(n));
}

std::string join_fields(std::span<const std::string_view> fields){
    std::string line;
    std::size_t total = 0;
    for (const auto f : fields) total += f.size() + 1;
    line.reserve(total);
    for (std::size_t i = 0; i < fields.size(); ++i){
        if (i != 0) line.push_back(',');
#ifndef NDEBUG
        assert(fields[i].find_first_of(",\n\r") == std::string_view::npos &&
               "CSV field must not contain ',', '\\n', or '\\r'");
#endif
        line.append(fields[i]);
    }
    return line;
}

std::string join_fields(std::initializer_list<std::string_view> fields){
    return join_fields(std::span<const std::string_view>(fields.begin(), fields.size()));
}

std::string join_fields(std::span<const std::string> fields){
    std::vector<std::string_view> views;
    views.reserve(fields.size());
    for (const auto& f : fields) views.emplace_back(f);
    return join_fields(std::span<const std::string_view>(views));
}

CsvWriter::CsvWriter(const std::filesystem::path& path) : out_(path, std::ios::binary | std::ios::trunc) {
    if (!out_) throw std::runtime_error("CsvWriter: cannot open " + path.string());
}

void CsvWriter::write_header(std::span<const std::string_view> columns){
    assert(!has_header_);
    out_ << join_fields(columns) << '\n';
    has_header_ = true;
}

void CsvWriter::write_header(std::initializer_list<std::string_view> columns){
    write_header(std::span<const std::string_view>(columns.begin(), columns.size()));
}

void CsvWriter::write_header(std::span<const std::string> columns){
    assert(!has_header_);
    out_ << join_fields(columns) << '\n';
    has_header_ = true;
}

void CsvWriter::write_row(std::span<const std::string_view> fields){
    assert(has_header_ && "write_header must be called first");
    out_ << join_fields(fields) << '\n';
}

void CsvWriter::write_row(std::initializer_list<std::string_view> fields){
    write_row(std::span<const std::string_view>(fields.begin(), fields.size()));
}

void CsvWriter::write_row(std::span<const std::string> fields){
    assert(has_header_ && "write_header must be called first");
    out_ << join_fields(fields) << '\n';
}

void CsvWriter::flush(){ out_.flush(); }

}// namespace opt