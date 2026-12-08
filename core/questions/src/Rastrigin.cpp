/**
 * @file Rastrigin.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief Rastrigin 问题实现（可分离多峰，每维约有 10 个局部井）
 */

#include "Rastrigin.h"

#include <cmath>
#include <cstddef>
#include <numbers>

#include "opt/Runner.h"

namespace opt::problems {

static_assert(Problem<Rastrigin>);
static_assert(PointwiseProblem<Rastrigin>);
static_assert(DiagnosableProblem<Rastrigin>);

Box Rastrigin::box(Index dimension) {
    return Box::uniform(dimension, Real(-5.12), Real(5.12));
}

Real Rastrigin::evaluate(const Vector& x) {
    const Index d = x.size();
    Real sum = 10.0 * static_cast<Real>(d);
    for (Index i = 1; i <= d; ++i) {
        const Real xi = x[i - 1];
        sum += xi * xi - 10.0 * std::cos(2.0 * std::numbers::pi_v<Real> * xi);
    }
    return sum;
}

Real Rastrigin::reference_value(Index /*dimension*/) { return 0.0; }

Vector Rastrigin::reference_point(Index dimension) { return Vector(dimension, Real(0)); }

NamedValues Rastrigin::diagnostics(const Vector& x) {
    // 利用恒等式 f = Q + W，其中 Q = sum x_i^2（大尺度位置），W = 10*sum(1 - cos(2*pi*x_i))（井内偏移）；
    // |x_i| < 0.5 近似表示该维已进入原点附近的中心井吸引域。
    const Index d = x.size();
    Real Q = 0.0;
    Real W = 0.0;
    std::size_t center = 0;

    for (Index i = 0; i < d; ++i) {
        const Real xi = x[i];
        Q += xi * xi;
        W += 10.0 * (1.0 - std::cos(2.0 * std::numbers::pi_v<Real> * xi));
        if (std::abs(xi) < 0.5) ++center;
    }

    return {
        {"center_ratio", static_cast<Real>(center) / static_cast<Real>(d)},
        {"Q",            Q},
        {"W",            W},
    };
}

void Rastrigin::start() { run_experiment(ExperimentConfig::from_env()); }

void Rastrigin::run_experiment(const ExperimentConfig& config) {
    (void)run_problem<Rastrigin>(config);
}

} // namespace opt::problems
