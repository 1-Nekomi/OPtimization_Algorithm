/**
 * @file Griewank.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief Griewank 测试函数定义：sum(x_i^2)/4000 - prod(cos(x_i/sqrt(i))) + 1, x_i in [-600, 600]
 */

#pragma once

#include <cstdint>
#include <string_view>

#include "opt/Experiment.h"
#include "opt/Problem.h"

namespace opt::problems {

struct Griewank {
    static constexpr std::string_view name = "Griewank";
    static constexpr std::uint32_t    id   = 5;

    static Box         box(Index dimension);
    static Real        evaluate(const Vector& x);
    static Real        reference_value(Index dimension);
    static Vector      reference_point(Index dimension);
    static NamedValues diagnostics(const Vector& x);

    static void start();
    static void run_experiment(const ExperimentConfig& config);
};

} // namespace opt::problems
