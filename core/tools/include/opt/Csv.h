/**
 * @file Csv.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/6
 * @brief 用于输出csv格式的成果文件接口
 */
#pragma once

#include<filesystem>
#include<fstream>
#include<initializer_list>
#include<span>
#include<string>
#include<string_view>

#include"opt/Types.h"

namespace opt{

/**
 * @brief 将实数格式化为字符串
 * @param[in] value 实数
 * @return 格式化后的字符串
 */
std::string format_real(Real value);

/**
 * @brief 把字段用','连接成一行（无换行）
 * @param[in] fields 需要连接的字符串序列
 * @return 连接完成后的字符串
 * @note Debug下断言每个字段不含','、'\n'、'\r'
 */
std::string join_fields(std::span<const std::string_view> fields);
std::string join_fields(std::initializer_list<std::string_view> fields);
std::string join_fields(std::span<const std::string> fields);

class CsvWriter{
public:
    /**
     * @brief 以覆盖形式打开path
     * @param[in] path 文件系统路径
     */
    explicit CsvWriter(const std::filesystem::path& path);

    /**
     * @brief 默认析构：std::ofstream的析构会刷新缓存并关闭文件
     */
    ~CsvWriter() = default;

    CsvWriter(const CsvWriter&) = delete;
    CsvWriter& operator=(const CsvWriter&) = delete;
    CsvWriter(CsvWriter&&) = default;
    CsvWriter& operator=(CsvWriter&&) = default;

    void write_header(std::span<const std::string_view> columns);
    void write_header(std::initializer_list<std::string_view> columns);
    void write_header(std::span<const std::string> columns);

    void write_row(std::span<const std::string_view> fields);
    void write_row(std::initializer_list<std::string_view> fields);
    void write_row(std::span<const std::string> fields);

    void flush();

private:
    std::ofstream out_;
    bool has_header_ = false;
};

}// namespace opt