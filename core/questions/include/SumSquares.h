/**
 * @file SumSquares.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief SumSquares 测试函数定义：f(x) = sum_{i=1}^d i * x_i^2, x_i in [-5.12, 5.12]
 */

#pragma once

#include <cstdint>
#include <string_view>

#include "opt/Experiment.h"
#include "opt/Problem.h"

namespace opt::problems {

struct SumSquares {
    static constexpr std::string_view name = "SumSquares";
    static constexpr std::uint32_t    id   = 0; // 固定题号，参与随机种子派生

    static Box         box(Index dimension);
    static Real        evaluate(const Vector& x);
    static Real        reference_value(Index dimension);
    static Vector      reference_point(Index dimension);
    static NamedValues diagnostics(const Vector& x);

    static void start();
    static void run_experiment(const ExperimentConfig& config);
};

} // namespace opt::problems
