/**
 * @file RandomSearch.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/6
 * @brief 随机算法接口的实现
 */

#include "RandomSearch.h"

#include <algorithm>
#include <vector>

#include "Detail.h"

namespace opt {

RandomSearchSolver::RandomSearchSolver(RandomSearchConfig config) : config_(config) {
    if(config_.batch == 0) config_.batch = 1;   // 容错：0没有意义
}

SolveResult RandomSearchSolver::solve(SolveContext& ctx) {
    Evaluator& ev  = ctx.evaluator;
    Rng& rng = ctx.rng;
    const Index d  = ctx.start.size();

    //预算为0的边界
    if(ev.remaining() == 0) return detail::make_result(ctx);

    //评价共享起点 = 第 1 个候选
    ev.evaluate(ctx.start);

    //批缓冲（在循环外分配，避免每批重新分配）
    std::vector<Vector> batch;
    std::vector<Real> values;
    batch.reserve(config_.batch);
    values.resize(config_.batch);

    //主循环
    while(ev.remaining() > 0){
        const std::size_t k = std::min(config_.batch, ev.remaining());

        batch.clear();
        batch.reserve(k);
        for(std::size_t i = 0; i < k; ++i){
            Vector u(d);
            for (Index j = 0; j < d; ++j) u[j] = rng.uniform();
            batch.push_back(std::move(u));
        }

        // values 可能是上一轮的更大尺寸；evaluate_batch 只看前 k 个
        ev.evaluate_batch(std::span<const Vector>(batch.data(), k),
                          std::span<Real>(values.data(), k));
    }

    //返回
    return detail::make_result(ctx);
}

}  //namespace opt