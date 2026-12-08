/**
 * @file Michalewicz.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief Michalewicz 测试函数定义：-sum_{i=1}^d sin(x_i) * sin^20(i * x_i^2 / pi), x_i in [0, pi]
 */

#pragma once

#include <cstdint>
#include <string_view>

#include "opt/Experiment.h"
#include "opt/Problem.h"

namespace opt::problems {

struct Michalewicz {
    static constexpr std::string_view name = "Michalewicz";
    static constexpr std::uint32_t    id   = 7;

    static Box         box(Index dimension);
    static Real        evaluate(const Vector& x);
    static Real        reference_value(Index dimension);
    static NamedValues diagnostics(const Vector& x);

    static void start();
    static void run_experiment(const ExperimentConfig& config);
};

} // namespace opt::problems
