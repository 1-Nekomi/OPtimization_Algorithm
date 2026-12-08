/**
 * @file SumSquares.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief SumSquares 问题实现（严格凸、可分离、条件数等于维数 d）
 */

#include "SumSquares.h"

#include "opt/Runner.h"

namespace opt::problems {

static_assert(Problem<SumSquares>);
static_assert(PointwiseProblem<SumSquares>);
static_assert(DiagnosableProblem<SumSquares>);

Box SumSquares::box(Index dimension) {
    return Box::uniform(dimension, Real(-5.12), Real(5.12));
}

Real SumSquares::evaluate(const Vector& x) {
    const Index d = x.size();
    Real sum = 0.0;
    // 用 1-based 数学下标 i 对应 x[i - 1]，权重从 1 到 d；保持正向累加保证浮点舍入一致
    for (Index i = 1; i <= d; ++i) {
        const Real xi = x[i - 1];
        sum += static_cast<Real>(i) * xi * xi;
    }
    return sum;
}

Real SumSquares::reference_value(Index /*dimension*/) { return 0.0; }

Vector SumSquares::reference_point(Index dimension) { return Vector(dimension, Real(0)); }

NamedValues SumSquares::diagnostics(const Vector& x) {
    // 拆成前后两半区的加权贡献，方便检查高权重维度（51..100）是否被充分优化
    const Index d = x.size();
    const Index half = d / 2;

    Real low = 0.0;
    Real high = 0.0;
    for (Index i = 1; i <= d; ++i) {
        const Real term = static_cast<Real>(i) * x[i - 1] * x[i - 1];
        if (i <= half) {
            low += term;
        } else {
            high += term;
        }
    }
    return {{"low_half", low}, {"high_half", high}};
}

void SumSquares::start() { run_experiment(ExperimentConfig::from_env()); }

void SumSquares::run_experiment(const ExperimentConfig& config) {
    (void)run_problem<SumSquares>(config);
}

} // namespace opt::problems
