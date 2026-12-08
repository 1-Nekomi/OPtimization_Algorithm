/**
 * @file Levy.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief Levy 测试函数定义（变量变换 w_i = 1 + (x_i - 1)/4，x_i in [-10, 10]）
 */

#pragma once

#include <cstdint>
#include <string_view>

#include "opt/Experiment.h"
#include "opt/Problem.h"

namespace opt::problems {

struct Levy {
    static constexpr std::string_view name = "Levy";
    static constexpr std::uint32_t    id   = 6;

    static Box         box(Index dimension);
    static Real        evaluate(const Vector& x);
    static Real        reference_value(Index dimension);
    static Vector      reference_point(Index dimension);
    static NamedValues diagnostics(const Vector& x);

    static void start();
    static void run_experiment(const ExperimentConfig& config);
};

} // namespace opt::problems
