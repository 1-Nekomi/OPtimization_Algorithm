/**
 * @file Schwefel.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief Schwefel 测试函数定义：418.9829*d - sum_{i=1}^d x_i * sin(sqrt(|x_i|)), x_i in [-500, 500]
 */

#pragma once

#include <cstdint>
#include <string_view>

#include "opt/Experiment.h"
#include "opt/Problem.h"

namespace opt::problems {

struct Schwefel {
    static constexpr std::string_view name = "Schwefel";
    static constexpr std::uint32_t    id   = 8;

    static Box         box(Index dimension);
    static Real        evaluate(const Vector& x);
    static Real        reference_value(Index dimension);
    static Vector      reference_point(Index dimension);
    static NamedValues diagnostics(const Vector& x);

    static void start();
    static void run_experiment(const ExperimentConfig& config);
};

} // namespace opt::problems
