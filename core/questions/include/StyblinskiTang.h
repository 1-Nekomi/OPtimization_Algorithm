/**
 * @file StyblinskiTang.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief StyblinskiTang 测试函数定义：0.5 * sum_{i=1}^d (x_i^4 - 16*x_i^2 + 5*x_i), x_i in [-5, 5]
 */

#pragma once

#include <cstdint>
#include <string_view>

#include "opt/Experiment.h"
#include "opt/Problem.h"

namespace opt::problems {

struct StyblinskiTang {
    static constexpr std::string_view name = "StyblinskiTang";
    static constexpr std::uint32_t    id   = 9;

    static Box         box(Index dimension);
    static Real        evaluate(const Vector& x);
    static Real        reference_value(Index dimension);
    static Vector      reference_point(Index dimension);
    static NamedValues diagnostics(const Vector& x);

    static void start();
    static void run_experiment(const ExperimentConfig& config);
};

} // namespace opt::problems
