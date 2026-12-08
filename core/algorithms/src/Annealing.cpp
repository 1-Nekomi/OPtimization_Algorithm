/**
 * @file Annealing.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/6
 * @brief 单链模拟退火求解器的具体实现
 */

#include "Annealing.h"

#include <algorithm>
#include <cmath>
#include <span>
#include <utility>
#include <vector>

#include "Detail.h"

namespace opt {

AnnealingSolver::AnnealingSolver(AnnealingConfig config) : config_(config) {
    // 防止外部传入 NaN、负数或越界概率导致 log/pow 算出非法温度
    if (!std::isfinite(config_.target_accept) || config_.target_accept <= 0.0 ||
        config_.target_accept >= 1.0) {
        config_.target_accept = 0.8;
    }
    if (!std::isfinite(config_.cooling_ratio) || config_.cooling_ratio <= 0.0) {
        config_.cooling_ratio = 1e-3;
    }
    if (!std::isfinite(config_.sigma0) || config_.sigma0 <= 0.0) {
        config_.sigma0 = 0.08;
    }
    if (!std::isfinite(config_.sigma_final) || config_.sigma_final <= 0.0) {
        config_.sigma_final = 0.002;
    }
    if (!std::isfinite(config_.single_coord_prob) || config_.single_coord_prob < 0.0 ||
        config_.single_coord_prob > 1.0) {
        config_.single_coord_prob = 0.8;
    }
    if (config_.multi_coord_count == 0) {
        config_.multi_coord_count = 1;
    }
    if (!std::isfinite(config_.fallback_delta) || config_.fallback_delta <= 0.0) {
        config_.fallback_delta = 1.0;
    }
}

Real AnnealingSolver::compute_initial_temperature(std::vector<Real> deltas) const {
    // 十道题目标值量级差了好几个数量级，不能写死初温。
    // 这里让典型上坡幅度 m 满足 exp(-m / T0) = target_accept，反解出 T0 = m / (-ln(target_accept))。
    // 统计 m 时用中位数而不是均值，避免个别离群大上坡把初温拉爆成纯随机游走。

    // 1) 优先收集上坡样本（delta > 0）
    std::vector<Real> sample;
    sample.reserve(deltas.size());
    for (const Real d : deltas) {
        if (d > 0.0) sample.push_back(d);
    }

    // 2) 如果起点刚好在局部高点、64 个邻居全是下坡，退而求其次取非零差值的绝对值
    if (sample.empty()) {
        for (const Real d : deltas) {
            if (d != 0.0) sample.push_back(std::abs(d));
        }
    }

    // 3) 极端情况：校准区域完全平坦（或预算太小 kc == 0），用 fallback_delta 兜底防止 T0 = 0
    const Real m = sample.empty() ? config_.fallback_delta : detail::median(std::move(sample));

    const Real denom = -std::log(config_.target_accept);
    if (!(denom > 0.0) || !std::isfinite(m) || m <= 0.0) {
        return 1.0;
    }
    return m / denom;
}

Vector AnnealingSolver::make_neighbor(const Vector& base, Real sigma, Rng& rng,
                                      std::vector<Index>& scratch,
                                      std::vector<Index>& selected) const {
    const Index d = base.size();

    // 高维（如 d=100）下如果一次改全部坐标，新点大概率严重变差、接受率很低；
    // 所以 d >= dim_threshold 时大部分情况只动 1 维，20% 概率同时动 4 维做小幅协同跳转。
    // 低维测试（d < 4）直接全维扰动，跳过 bernoulli 采样。
    Index k = d;
    if (d >= config_.dim_threshold) {
        k = rng.bernoulli(config_.single_coord_prob) ? 1 : config_.multi_coord_count;
        k = std::min(k, d);
    }

    // 用部分 Fisher-Yates 不重复抽取 k 个坐标下标，只需消耗 k 次 rng.index
    detail::sample_distinct_indices(rng, d, k, scratch, std::span<Index>(selected.data(), k));

    // 只扰动并反射被选中的坐标；未选中的分量本来就在 [0,1] 内，不用碰
    Vector candidate = base;
    for (Index j = 0; j < k; ++j) {
        const Index c = selected[j];
        candidate[c] = Box::reflect_unit(candidate[c] + sigma * rng.normal());
    }
    return candidate;
}

SolveResult AnnealingSolver::solve(SolveContext& ctx) {
    Evaluator& ev  = ctx.evaluator;
    Rng& rng = ctx.rng;
    const Index d  = ctx.start.size();
    const std::size_t budget = ev.budget();

    // 预算为 0 时直接返回空结果（best_f = +inf）
    if (ev.remaining() == 0) return detail::make_result(ctx);

    // ---------- 阶段 A：评价共享起点 ----------
    // current / current_f 表示马尔可夫链“当前状态”，允许按概率接受变差；
    // 历史最优完全交给 Evaluator 单独记录，两者不能混用。
    const Real f0 = ev.evaluate(ctx.start);
    Vector current   = ctx.start;
    Real current_f = f0;

    // 两个下标缓冲都在循环外按 d 分配一次，恒有 k <= d，不会越界
    std::vector<Index> scratch(d);
    std::vector<Index> selected(d);

    // ---------- 阶段 B：初始温度校准 ----------
    // 至少保留 1 次给主循环（加上起点共 2 次），否则预算为 2 时退火一步都跑不到。
    // 正式配置 budget = 10000 时 kc = 64。
    const std::size_t reserve_for_main = (budget >= 2) ? (budget - 2) : 0;
    const std::size_t kc = std::min(config_.calibration_samples, reserve_for_main);

    std::vector<Real> deltas;
    deltas.reserve(kc);
    for (std::size_t s = 0; s < kc; ++s) {
        // 校准点都独立地从 ctx.start 出发，不能链式更新 current；
        // 但它们通过 ev.evaluate 真实计入了预算，若碰巧出现更优点也会自动更新历史最优。
        const Vector v = make_neighbor(ctx.start, config_.sigma0, rng, scratch, selected);
        const Real fv = ev.evaluate(v);
        deltas.push_back(fv - f0);
    }

    const Real T0 = compute_initial_temperature(std::move(deltas));

    // ---------- 阶段 C：主退火循环 ----------
    // 这里必须提前算出总步数 steps 而不是 while (remaining() > 0)，
    // 因为温度 T 和步长 sigma 的几何衰减进度 s 需要分母 (steps - 1)。
    // 正式配置下：1 + 64 + 9935 = 10000，每步严格做 1 次评价。
    const std::size_t steps = budget - 1 - kc;

    Vector candidate;
    for (std::size_t j = 1; j <= steps; ++j) {
        // 分母用 steps - 1，确保第 1 步 s = 0（初温）、最后一步 s = 1（恰好降到 T0 * cooling_ratio）
        const Real s = (steps > 1)
                           ? static_cast<Real>(j - 1) / static_cast<Real>(steps - 1)
                           : Real(0);

        // 温度与步长按同一进度同步指数衰减，避免“高温配极小步长”或“低温配大步长”
        const Real T = detail::geometric(T0, T0 * config_.cooling_ratio, s);
        const Real sigma = detail::geometric(config_.sigma0, config_.sigma_final, s);

        candidate = make_neighbor(current, sigma, rng, scratch, selected);
        const Real fv = ev.evaluate(candidate);

        // Metropolis 准则：下坡或平坡必接受（不消耗随机数）；上坡按 exp(-delta / T) 接受
        const Real delta = fv - current_f;
        bool accept = (delta <= 0.0);
        if (!accept) {
            const Real w = rng.uniform();
            accept = (w < std::exp(-delta / T));
        }
        if (accept) {
            // 直接交换底层指针省掉一次 d 维拷贝；旧 current 留在 candidate 里，下轮会被覆盖
            current.swap(candidate);
            current_f = fv;
        }
    }

    return detail::make_result(ctx);
}

} // namespace opt
