/**
 * @file Rosenbrock.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief Rosenbrock 测试函数定义：f(x) = sum_{i=1}^{d-1} [100(x_{i+1}-x_i^2)^2 + (x_i-1)^2], x_i in [-2.048, 2.048]
 */

#pragma once

#include <cstdint>
#include <string_view>

#include "opt/Experiment.h"
#include "opt/Problem.h"

namespace opt::problems {

struct Rosenbrock {
    static constexpr std::string_view name = "Rosenbrock";
    static constexpr std::uint32_t    id   = 1;

    static Box         box(Index dimension);
    static Real        evaluate(const Vector& x);
    static Real        reference_value(Index dimension);
    static Vector      reference_point(Index dimension);
    static NamedValues diagnostics(const Vector& x);

    static void start();
    static void run_experiment(const ExperimentConfig& config);
};

} // namespace opt::problems
