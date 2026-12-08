/**
 * @file Levy.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/8
 * @brief Levy 问题实现（首项、中间和、末项三段式非对称正弦包络）
 */

#include "Levy.h"

#include <cmath>
#include <numbers>

#include "opt/Runner.h"

namespace opt::problems {

static_assert(Problem<Levy>);
static_assert(PointwiseProblem<Levy>);
static_assert(DiagnosableProblem<Levy>);

Box Levy::box(Index dimension) {
    return Box::uniform(dimension, Real(-10), Real(10));
}

Real Levy::evaluate(const Vector& x) {
    const Index d = x.size();
    if (d == 0) return 0.0;

    const Real pi = std::numbers::pi_v<Real>;
    Real sum = 0.0;

    // (1) 独立首项 sin^2(pi * w_1)
    const Real w1 = 1.0 + (x[0] - 1.0) * 0.25;
    const Real s1 = std::sin(pi * w1);
    sum += s1 * s1;

    // (2) 中间和 i = 1 .. d - 1（注意首维 w_1 既出现在首项也出现在这里；相位是 pi*w_i + 1 而非 pi*(w_i + 1)）
    for (Index i = 1; i < d; ++i) {
        const Real wi  = 1.0 + (x[i - 1] - 1.0) * 0.25;
        const Real dev = wi - 1.0;
        const Real s   = std::sin(pi * wi + 1.0);
        sum += dev * dev * (1.0 + 10.0 * s * s);
    }

    // (3) 末项 i = d（d == 1 时中间循环跳过，首项与末项共用 x[0]）
    {
        const Real wd  = 1.0 + (x[d - 1] - 1.0) * 0.25;
        const Real dev = wd - 1.0;
        const Real s   = std::sin(2.0 * pi * wd);
        sum += dev * dev * (1.0 + s * s);
    }

    return sum;
}

Real Levy::reference_value(Index /*dimension*/) { return 0.0; }

Vector Levy::reference_point(Index dimension) { return Vector(dimension, Real(1)); }

NamedValues Levy::diagnostics(const Vector& x) {
    const Index d = x.size();
    if (d == 0) return {};

    const Real pi = std::numbers::pi_v<Real>;
    Real dev2  = 0.0;
    Real first = 0.0;
    Real mid   = 0.0;
    Real last  = 0.0;

    // 满足 f = first + mid + last；dev2_mean 看 w 空间下整体偏离 1 的均方值
    for (Index i = 1; i <= d; ++i) {
        const Real t = (x[i - 1] - 1.0) * 0.25; // w_i - 1
        const Real w = 1.0 + t;
        dev2 += t * t;

        if (i == 1) {
            const Real s = std::sin(pi * w);
            first = s * s;
        }
        if (i < d) {
            const Real s = std::sin(pi * w + 1.0);
            mid += t * t * (1.0 + 10.0 * s * s);
        }
        if (i == d) {
            const Real s = std::sin(2.0 * pi * w);
            last = t * t * (1.0 + s * s);
        }
    }

    return {
        {"dev2_mean", dev2 / static_cast<Real>(d)},
        {"first",     first},
        {"mid",       mid},
        {"last",      last},
    };
}

void Levy::start() { run_experiment(ExperimentConfig::from_env()); }

void Levy::run_experiment(const ExperimentConfig& config) {
    (void)run_problem<Levy>(config);
}

} // namespace opt::problems
