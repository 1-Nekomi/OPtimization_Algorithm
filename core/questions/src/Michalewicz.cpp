/**
 * @file Michalewicz.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief Michalewicz 问题实现（可分离极窄峰，目标值恒 <= 0）
 */

#include "Michalewicz.h"

#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>

#include "opt/Runner.h"

namespace opt::problems {

static_assert(Problem<Michalewicz>);
static_assert(!PointwiseProblem<Michalewicz>);
static_assert(DiagnosableProblem<Michalewicz>);

Box Michalewicz::box(Index dimension) {
    return Box::uniform(dimension, Real(0), std::numbers::pi_v<Real>);
}

Real Michalewicz::evaluate(const Vector& x) {
    const Index d = x.size();
    const Real pi = std::numbers::pi_v<Real>;

    Real sum = 0.0;
    for (Index i = 1; i <= d; ++i) {
        const Real xi    = x[i - 1];
        const Real s1    = std::sin(xi);
        const Real phase = static_cast<Real>(i) * xi * xi / pi; // 注意是 i * x_i^2，不是 (i * x_i)^2
        const Real s2    = std::sin(phase);

        // 用平方链算 s2^20（5 次乘法），避开 std::pow 的通用路径开销
        const Real q2  = s2 * s2;
        const Real q4  = q2 * q2;
        const Real q8  = q4 * q4;
        const Real q16 = q8 * q8;
        const Real q20 = q16 * q4;

        sum += s1 * q20;
    }
    return -sum; // 统一在循环外取负
}

Real Michalewicz::reference_value(Index dimension) {
    // 离线逐维一维搜索预计算表：-sum_{i=1}^d max_{t in [0,pi]} sin(t) * sin^20(i*t^2/pi)
    switch (dimension) {
        case 1:   return -0.8013034100985531;
        case 2:   return -1.8013034100985532;
        case 3:   return -2.7603946799945596;
        case 5:   return -4.6876581790881495;
        case 10:  return -9.660151715641346;
        case 20:  return -19.63701359934943;
        case 50:  return -49.62483231828315;
        case 100: return -99.62019401659293;
        default:  return std::numeric_limits<Real>::quiet_NaN();
    }
}

NamedValues Michalewicz::diagnostics(const Vector& x) {
    // 统计单维贡献 g_i >= 0.8 的覆盖比例，并拆成前半维与后半维对照（后半维峰更密更窄）
    const Index d    = x.size();
    const Real  pi   = std::numbers::pi_v<Real>;
    const Index half = d / 2;
    const Index rest = d - half;

    std::size_t cover       = 0;
    std::size_t cover_first = 0;
    std::size_t cover_last  = 0;

    for (Index i = 1; i <= d; ++i) {
        const Real xi  = x[i - 1];
        const Real q   = std::sin(static_cast<Real>(i) * xi * xi / pi);
        const Real q2  = q * q;
        const Real q4  = q2 * q2;
        const Real q8  = q4 * q4;
        const Real q16 = q8 * q8;
        const Real q20 = q16 * q4;
        const Real gi  = std::sin(xi) * q20;

        if (gi >= 0.8) {
            ++cover;
            if (i <= half) {
                ++cover_first;
            } else {
                ++cover_last;
            }
        }
    }

    const Real nan = std::numeric_limits<Real>::quiet_NaN();
    return {
        {"cover_ratio", d > 0    ? static_cast<Real>(cover)       / static_cast<Real>(d)    : nan},
        {"cover_first", half > 0 ? static_cast<Real>(cover_first) / static_cast<Real>(half) : nan},
        {"cover_last",  rest > 0 ? static_cast<Real>(cover_last)  / static_cast<Real>(rest) : nan},
    };
}

void Michalewicz::start() { run_experiment(ExperimentConfig::from_env()); }

void Michalewicz::run_experiment(const ExperimentConfig& config) {
    (void)run_problem<Michalewicz>(config);
}

} // namespace opt::problems
