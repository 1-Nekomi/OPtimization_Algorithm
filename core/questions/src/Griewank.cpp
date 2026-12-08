/**
 * @file Griewank.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief Griewank 问题实现（二次大碗 + 余弦乘积涟漪）
 */

#include "Griewank.h"

#include <cmath>

#include "opt/Runner.h"

namespace opt::problems {

static_assert(Problem<Griewank>);
static_assert(PointwiseProblem<Griewank>);
static_assert(DiagnosableProblem<Griewank>);

Box Griewank::box(Index dimension) {
    return Box::uniform(dimension, Real(-600), Real(600));
}

Real Griewank::evaluate(const Vector& x) {
    const Index d = x.size();
    Real sum_sq = 0.0;
    Real prod   = 1.0; // 乘积初值必须为 1

    for (Index i = 1; i <= d; ++i) {
        const Real xi = x[i - 1];
        sum_sq += xi * xi;
        // 直接连乘不取对数：cos 可能为负，取 log 会出 NaN，且 d=100 下 double 不会下溢
        prod *= std::cos(xi / std::sqrt(static_cast<Real>(i)));
    }
    // 按规格先累加平方和再统一除以 4000，避免逐项除法引入不同舍入
    return sum_sq / 4000.0 - prod + 1.0;
}

Real Griewank::reference_value(Index /*dimension*/) { return 0.0; }

Vector Griewank::reference_point(Index dimension) { return Vector(dimension, Real(0)); }

NamedValues Griewank::diagnostics(const Vector& x) {
    // f = Q + C：Q 为大尺度平方项，C = 1 - prod 为余弦乘积项（只要有一维 cos 接近 0，C 就接近 1）
    const Index d = x.size();
    Real sum_sq = 0.0;
    Real prod   = 1.0;

    for (Index i = 1; i <= d; ++i) {
        const Real xi = x[i - 1];
        sum_sq += xi * xi;
        prod   *= std::cos(xi / std::sqrt(static_cast<Real>(i)));
    }
    return {
        {"Q", sum_sq / 4000.0},
        {"C", 1.0 - prod},
    };
}

void Griewank::start() { run_experiment(ExperimentConfig::from_env()); }

void Griewank::run_experiment(const ExperimentConfig& config) {
    (void)run_problem<Griewank>(config);
}

} // namespace opt::problems
