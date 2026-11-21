/**
 * @file Types.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University 2026/11/21
 * @brief 统一整个实验所需要的数据类型
 */

#pragma once

#include<cstddef>
#include<string>
#include<utility>
#include<vector>

namespace opt{

using Real = double; //统一浮点计算类型，尽量避免使用float
using Index = std::size_t; //索引类型
using Vector = std::vector<Real>; //实数向量，长度即问题从维数
using NamedValue = std::pair<std::string,Real>; //一个具名标量，用于诊断量输出（长表格式）
using NamedValues = std::vector<NamedValue>; //一组具名标量

} // namespace opt