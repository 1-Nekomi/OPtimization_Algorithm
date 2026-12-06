/**
 * @file Detail.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/6
 * @brief 用于给三个算法提供共同的操作
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

#include <opt/Rng.h>
#include <opt/Solver.h>

namespace opt::detail {

/**
 * @brief 在单位立方 [0,1)^d 中均匀采一个点。消耗 d 次 rng.uniform()。
 */
inline Vector sample_unit(Rng& rng, Index d){
    Vector u(d);
    for(Index i = 0;i < d;i++) u[i] = rng.uniform();
    return u;
}

/**
 * @brief 几何插值：s=0 返回 from，s=1 返回 to。
 * @note 用 from * pow(to/from, s) 实现；要求 from > 0 且 to > 0。
 */
inline Real geometric(Real from, Real to, Real s){
    //s=0 -> from; s=1 -> to
    return from * std::pow(to/from,s);
}

/**
 * @brief 在 [0, n) 中不重复地取 k 个下标（部分 Fisher–Yates），写入 out[0..k)。
 * @param scratch 长度 >= n 的工作区，函数内部会重置为 0..n-1
 * @param out     长度 = k 的输出
 * @throw std::invalid_argument k > n 或 scratch.size() < n 或 out.size() != k
 */
inline void sample_distinct_indices(Rng& rng, Index n, Index k,
                                    std::vector<Index>& scratch, std::span<Index> out)
{
    if(k > n) throw std::invalid_argument("k > n");
    if(scratch.size() < n) throw std::invalid_argument("scratch too small");
    if(out.size() != k) throw std::invalid_argument("out size mismatch");

    std::iota(scratch.begin(), scratch.begin() + static_cast<std::ptrdiff_t>(n), Index{0});   // 0,1,…,n-1
    for(Index j = 0; j < k; ++j) {
        const Index r = j + rng.index(n - j);    //每次 index 消耗 1 个样本
        std::swap(scratch[j], scratch[r]);
        out[j] = scratch[j];
    }
}

/// @brief 中位数。偶数个时取中间两个的平均。空输入返回 NaN。
inline Real median(std::vector<Real> values){
    if(values.empty()) return std::numeric_limits<Real>::quiet_NaN();
    const std::size_t mid = values.size() / 2;
    std::nth_element(values.begin(), values.begin() + static_cast<std::ptrdiff_t>(mid), values.end());
    if(values.size() % 2 == 1) return values[mid];
    // 偶数：需要前一半的最大值
    const Real upper = values[mid];
    std::nth_element(values.begin(), values.begin() + static_cast<std::ptrdiff_t>(mid - 1),
                     values.begin() + static_cast<std::ptrdiff_t>(mid));
    const Real lower = values[mid - 1];
    return 0.5 * (lower + upper);
}

/// @brief 由 evaluator 状态构造返回值。三个算法共用。
inline SolveResult make_result(SolveContext& ctx){
    return SolveResult{
        ctx.evaluator.best_u(),
        ctx.evaluator.best_f(),
        ctx.evaluator.used(),
    };
}

}  // namespace opt::detail