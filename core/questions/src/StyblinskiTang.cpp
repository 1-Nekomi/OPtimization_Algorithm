/**
 * @file StyblinskiTang.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief StyblinskiTang 问题实现（可分离非对称双井，负侧深井 -39.17、正侧浅井 -25.03）
 */

#include "StyblinskiTang.h"

#include <cmath>
#include <cstddef>
#include <limits>

#include "opt/Runner.h"

namespace opt::problems {

namespace {
// 4*t^3 - 32*t + 5 = 0 的关键驻点：负侧全局极小与两井之间的局部极大分界点
constexpr Real kOptCoord  = -2.903534027771177;
constexpr Real kOptPerDim = -39.16616570377141;
constexpr Real kLocalMax  =  0.1567312567803401;
} // namespace

static_assert(Problem<StyblinskiTang>);
static_assert(PointwiseProblem<StyblinskiTang>);
static_assert(DiagnosableProblem<StyblinskiTang>);

Box StyblinskiTang::box(Index dimension) {
    return Box::uniform(dimension, Real(-5), Real(5));
}

Real StyblinskiTang::evaluate(const Vector& x) {
    const Index d = x.size();
    Real sum = 0.0;
    for (Index i = 1; i <= d; ++i) {
        const Real xi = x[i - 1];
        const Real sq = xi * xi;
        // 线性项 +5*x_i 打破左右对称，使负侧井比正侧更深
        sum += sq * sq - 16.0 * sq + 5.0 * xi;
    }
    return 0.5 * sum; // 统一在求和外乘 0.5
}

Real StyblinskiTang::reference_value(Index dimension) {
    return static_cast<Real>(dimension) * kOptPerDim;
}

Vector StyblinskiTang::reference_point(Index dimension) {
    return Vector(dimension, kOptCoord);
}

NamedValues StyblinskiTang::diagnostics(const Vector& x) {
    // x_i < kLocalMax（而非 x_i < 0）才是负侧深井的真实吸引域；
    // 若一维都没进负井，well_dist 无定义，返回 NaN 而非误导性的 0。
    const Index d = x.size();
    std::size_t in_well = 0;
    Real dist_sum = 0.0;

    for (Index i = 0; i < d; ++i) {
        if (x[i] < kLocalMax) {
            ++in_well;
            dist_sum += std::abs(x[i] - kOptCoord);
        }
    }

    const Real well_ratio = static_cast<Real>(in_well) / static_cast<Real>(d);
    const Real well_dist  = (in_well > 0)
                                ? (dist_sum / static_cast<Real>(in_well))
                                : std::numeric_limits<Real>::quiet_NaN();

    return {
        {"well_ratio", well_ratio},
        {"well_dist",  well_dist},
    };
}

void StyblinskiTang::start() { run_experiment(ExperimentConfig::from_env()); }

void StyblinskiTang::run_experiment(const ExperimentConfig& config) {
    (void)run_problem<StyblinskiTang>(config);
}

} // namespace opt::problems
