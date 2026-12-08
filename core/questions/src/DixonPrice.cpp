/**
 * @file DixonPrice.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief DixonPrice 问题实现（链式递推耦合，最优点沿链收敛至 0.5）
 */

#include "DixonPrice.h"

#include <algorithm>
#include <cmath>

#include "opt/Runner.h"

namespace opt::problems {

static_assert(Problem<DixonPrice>);
static_assert(PointwiseProblem<DixonPrice>);
static_assert(DiagnosableProblem<DixonPrice>);

Box DixonPrice::box(Index dimension) {
    return Box::uniform(dimension, Real(-10), Real(10));
}

Real DixonPrice::evaluate(const Vector& x) {
    const Index d = x.size();
    if (d == 0) return 0.0;

    // 首维锚定项 (x_1 - 1)^2
    const Real dev1 = x[0] - 1.0;
    Real sum = dev1 * dev1;

    // 链式项从 i = 2 开始，x[i - 1] 是 x_i，x[i - 2] 是 x_{i-1}
    for (Index i = 2; i <= d; ++i) {
        const Real xi  = x[i - 1];
        const Real xp  = x[i - 2];
        const Real gap = 2.0 * xi * xi - xp;
        sum += static_cast<Real>(i) * gap * gap;
    }
    return sum;
}

Real DixonPrice::reference_value(Index /*dimension*/) { return 0.0; }

Vector DixonPrice::reference_point(Index dimension) {
    // 递推 x_1 = 1, x_i = sqrt(x_{i-1} / 2)；末维正负两根均最优，这里固定取正根
    Vector x(dimension, Real(0));
    if (dimension == 0) return x;

    x[0] = 1.0;
    for (Index i = 1; i < dimension; ++i) {
        x[i] = std::sqrt(x[i - 1] / 2.0);
    }
    return x;
}

NamedValues DixonPrice::diagnostics(const Vector& x) {
    const Index d = x.size();
    if (d == 0) return {};

    const Real anchor = (x[0] - 1.0) * (x[0] - 1.0);

    // 后半段高权重链式残差和；下界 clamp 到 2，防止 d == 1 时访问 x[i - 2] 越界
    const Index half  = d / 2;
    const Index start = std::max<Index>(2, half + 1);
    Real chain = 0.0;
    for (Index i = start; i <= d; ++i) {
        const Real gap = 2.0 * x[i - 1] * x[i - 1] - x[i - 2];
        chain += static_cast<Real>(i) * gap * gap;
    }

    // 末维只以平方形式出现，+x_d 与 -x_d 等价，算距离时取较近的那个参考点
    const Vector ref = reference_point(d);
    Real sq = 0.0;
    Real sq_neg = 0.0;
    for (Index i = 0; i < d; ++i) {
        const Real t = x[i] - ref[i];
        sq += t * t;

        const Real rr = (i + 1 == d) ? -ref[i] : ref[i];
        const Real tn = x[i] - rr;
        sq_neg += tn * tn;
    }
    const Real dist_ref = std::sqrt(std::min(sq, sq_neg) / static_cast<Real>(d));

    return {
        {"anchor",     anchor},
        {"tail_chain", chain},
        {"dist_ref",   dist_ref},
    };
}

void DixonPrice::start() { run_experiment(ExperimentConfig::from_env()); }

void DixonPrice::run_experiment(const ExperimentConfig& config) {
    (void)run_problem<DixonPrice>(config);
}

} // namespace opt::problems
