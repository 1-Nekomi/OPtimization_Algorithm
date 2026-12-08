/**
 * @file Schwefel.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief Schwefel 问题实现（题面常数固定为 418.9829，全局最优靠近右边界 420.9687）
 */

#include "Schwefel.h"

#include <cmath>
#include <cstddef>

#include "opt/Runner.h"

namespace opt::problems {

namespace {
// 必须严格保留题面有限小数 418.9829，不能替换成 418.98288727243374，
// 否则 d=100 的理论最优会从 0.0012727566 偏移成 0，与题面定义不符。
constexpr Real kProblemConst  = 418.9829;
constexpr Real kPerDimOptimum = 418.98288727243374;
constexpr Real kOptCoord      = 420.9687463599821;
constexpr Real kWindow        = 25.0; // 全局井吸引域内的近似窗口半径
} // namespace

static_assert(Problem<Schwefel>);
static_assert(PointwiseProblem<Schwefel>);
static_assert(DiagnosableProblem<Schwefel>);

Box Schwefel::box(Index dimension) {
    return Box::uniform(dimension, Real(-500), Real(500));
}

Real Schwefel::evaluate(const Vector& x) {
    const Index d = x.size();
    Real sum = 0.0;
    for (Index i = 1; i <= d; ++i) {
        const Real xi = x[i - 1];
        // abs 只加在 sqrt 里面，外层乘数 xi 必须保留正负号
        sum += xi * std::sin(std::sqrt(std::abs(xi)));
    }
    return kProblemConst * static_cast<Real>(d) - sum;
}

Real Schwefel::reference_value(Index dimension) {
    return static_cast<Real>(dimension) * (kProblemConst - kPerDimOptimum);
}

Vector Schwefel::reference_point(Index dimension) {
    return Vector(dimension, kOptCoord);
}

NamedValues Schwefel::diagnostics(const Vector& x) {
    // near_ratio 看有多少维落入了全局井窗口；gap_per_dim 看平均每维离理论最优还差多少
    const Index d = x.size();
    std::size_t near = 0;
    Real sum_h = 0.0;

    for (Index i = 0; i < d; ++i) {
        const Real xi = x[i];
        sum_h += xi * std::sin(std::sqrt(std::abs(xi)));
        if (std::abs(xi - kOptCoord) <= kWindow) ++near;
    }

    const Real f   = kProblemConst * static_cast<Real>(d) - sum_h;
    const Real ref = reference_value(d);
    return {
        {"near_ratio",  static_cast<Real>(near) / static_cast<Real>(d)},
        {"gap_per_dim", (f - ref) / static_cast<Real>(d)},
    };
}

void Schwefel::start() { run_experiment(ExperimentConfig::from_env()); }

void Schwefel::run_experiment(const ExperimentConfig& config) {
    (void)run_problem<Schwefel>(config);
}

} // namespace opt::problems
