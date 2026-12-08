/**
 * @file DixonPrice.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief DixonPrice 测试函数定义：f(x) = (x_1-1)^2 + sum_{i=2}^d i*(2*x_i^2 - x_{i-1})^2, x_i in [-10, 10]
 */

#pragma once

#include <cstdint>
#include <string_view>

#include "opt/Experiment.h"
#include "opt/Problem.h"

namespace opt::problems {

struct DixonPrice {
    static constexpr std::string_view name = "DixonPrice";
    static constexpr std::uint32_t    id   = 2;

    static Box         box(Index dimension);
    static Real        evaluate(const Vector& x);
    static Real        reference_value(Index dimension);
    static Vector      reference_point(Index dimension);
    static NamedValues diagnostics(const Vector& x);

    static void start();
    static void run_experiment(const ExperimentConfig& config);
};

} // namespace opt::problems
