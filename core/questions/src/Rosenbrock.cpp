/**
 * @file Rosenbrock.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief Rosenbrock 问题实现（相邻坐标耦合的弯曲窄谷）
 */

#include "Rosenbrock.h"

#include <cmath>

#include "opt/Runner.h"

namespace opt::problems {

static_assert(Problem<Rosenbrock>);
static_assert(PointwiseProblem<Rosenbrock>);
static_assert(DiagnosableProblem<Rosenbrock>);

Box Rosenbrock::box(Index dimension) {
    return Box::uniform(dimension, Real(-2.048), Real(2.048));
}

Real Rosenbrock::evaluate(const Vector& x) {
    const Index d = x.size();
    Real sum = 0.0;
    // 求和上界是 d - 1：末维 x_d 只作为第 d - 1 项里的 x_{i+1} 参与计算
    for (Index i = 1; i < d; ++i) {
        const Real xi  = x[i - 1];
        const Real xn  = x[i]; // x_{i+1}
        const Real gap = xn - xi * xi;
        const Real dev = xi - 1.0;
        sum += 100.0 * gap * gap + dev * dev;
    }
    return sum;
}

Real Rosenbrock::reference_value(Index /*dimension*/) { return 0.0; }

Vector Rosenbrock::reference_point(Index dimension) { return Vector(dimension, Real(1)); }

NamedValues Rosenbrock::diagnostics(const Vector& x) {
    // 把目标拆成“离谷底有多远 (V)”和“沿谷底离 1 有多远 (A)”，另记全维均方根偏差 rms_dev
    const Index d = x.size();
    Real valley = 0.0;
    Real dev    = 0.0;
    Real sq     = 0.0;

    for (Index i = 1; i < d; ++i) {
        const Real gap = x[i] - x[i - 1] * x[i - 1];
        valley += 100.0 * gap * gap;
        const Real t = x[i - 1] - 1.0;
        dev += t * t;
    }
    for (Index i = 0; i < d; ++i) {
        const Real t = x[i] - 1.0;
        sq += t * t;
    }

    return {
        {"V",       valley},
        {"A",       dev},
        {"rms_dev", std::sqrt(sq / static_cast<Real>(d))},
    };
}

void Rosenbrock::start() { run_experiment(ExperimentConfig::from_env()); }

void Rosenbrock::run_experiment(const ExperimentConfig& config) {
    (void)run_problem<Rosenbrock>(config);
}

} // namespace opt::problems
