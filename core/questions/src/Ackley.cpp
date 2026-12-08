/**
 * @file Ackley.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief Ackley 问题实现（外围近乎平坦的多峰波纹 + 中心深谷）
 */

#include "Ackley.h"

#include <cmath>
#include <numbers>

#include "opt/Runner.h"

namespace opt::problems {

static_assert(Problem<Ackley>);
static_assert(PointwiseProblem<Ackley>);
static_assert(DiagnosableProblem<Ackley>);

Box Ackley::box(Index dimension) {
    return Box::uniform(dimension, Real(-32.768), Real(32.768));
}

Real Ackley::evaluate(const Vector& x) {
    const Index d = x.size();
    const Real inv_d = 1.0 / static_cast<Real>(d);

    Real sum_sq  = 0.0;
    Real sum_cos = 0.0;
    for (Index i = 1; i <= d; ++i) {
        const Real xi = x[i - 1];
        sum_sq  += xi * xi;
        sum_cos += std::cos(2.0 * std::numbers::pi_v<Real> * xi);
    }

    // 先求和再乘 1/d，且保持 "+ 20.0 + e" 的左结合顺序，与文档验值口径一致
    const Real rms   = std::sqrt(sum_sq * inv_d);
    const Real cmean = sum_cos * inv_d;
    return -20.0 * std::exp(-0.2 * rms)
           - std::exp(cmean)
           + 20.0
           + std::numbers::e_v<Real>;
}

Real Ackley::reference_value(Index /*dimension*/) { return 0.0; }

Vector Ackley::reference_point(Index dimension) { return Vector(dimension, Real(0)); }

NamedValues Ackley::diagnostics(const Vector& x) {
    // R 衡量离原点的均方根半径，C 衡量余弦相位对齐程度（最优处 R = 0, C = 1）
    const Index d = x.size();
    const Real inv_d = 1.0 / static_cast<Real>(d);

    Real sum_sq  = 0.0;
    Real sum_cos = 0.0;
    for (Index i = 0; i < d; ++i) {
        sum_sq  += x[i] * x[i];
        sum_cos += std::cos(2.0 * std::numbers::pi_v<Real> * x[i]);
    }

    return {
        {"R", std::sqrt(sum_sq * inv_d)},
        {"C", sum_cos * inv_d},
    };
}

void Ackley::start() { run_experiment(ExperimentConfig::from_env()); }

void Ackley::run_experiment(const ExperimentConfig& config) {
    (void)run_problem<Ackley>(config);
}

} // namespace opt::problems
