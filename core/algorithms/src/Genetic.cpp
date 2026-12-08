/**
 * @file Genetic.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/6
 * @brief 实数编码代际遗传算法求解器的具体实现
 */

#include "Genetic.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <utility>
#include <vector>

#include "Detail.h"

namespace opt {

GeneticSolver::GeneticSolver(GeneticConfig config) : config_(config) {
    // 至少要有 2 个个体且精英数严格小于种群数，否则每代新子代数 P - E == 0 会死循环
    if (config_.population < 2) config_.population = 2;
    if (config_.elite_count >= config_.population) config_.elite_count = 0;
    if (config_.tournament_size < 1) config_.tournament_size = 1;

    if (!std::isfinite(config_.crossover_prob) || config_.crossover_prob < 0.0 ||
        config_.crossover_prob > 1.0) {
        config_.crossover_prob = 0.9;
    }
    if (!std::isfinite(config_.mutation_scale) || config_.mutation_scale < 0.0) {
        config_.mutation_scale = 1.0;
    }
    if (!std::isfinite(config_.sigma0) || config_.sigma0 <= 0.0) {
        config_.sigma0 = 0.08;
    }
    if (!std::isfinite(config_.sigma_final) || config_.sigma_final <= 0.0) {
        config_.sigma_final = 0.005;
    }
}

Index GeneticSolver::tournament(const std::vector<Individual>& pop, std::size_t k, Rng& rng) {
    // 有放回随机挑 k 个候选，优秀个体有机会被多次选中从而提供选择压力
    Index best = rng.index(pop.size());
    for (std::size_t t = 1; t < k; ++t) {
        const Index c = rng.index(pop.size());
        // 用严格小于：目标值相等时保留先抽到的个体，保证行为确定
        if (pop[c].f < pop[best].f) best = c;
    }
    return best;
}

std::vector<Index> GeneticSolver::select_elites(const std::vector<Individual>& pop,
                                                std::size_t count) {
    // 只取前 count 名，用 partial_sort 比全排序省事且不需要消耗任何评价或随机数
    std::vector<Index> order(pop.size());
    std::iota(order.begin(), order.end(), Index{0});
    std::partial_sort(order.begin(),
                      order.begin() + static_cast<std::ptrdiff_t>(count),
                      order.end(),
                      [&pop](Index a, Index b) {
                          if (pop[a].f != pop[b].f) return pop[a].f < pop[b].f;
                          return a < b; // 同分按下标稳定排序，保证可复现
                      });
    order.resize(count);
    return order;
}

Vector GeneticSolver::make_child(const Vector& p1, const Vector& p2, Real sigma, Rng& rng) const {
    const Index d = p1.size();
    Vector child(d);

    // 1) 均匀交叉：高维连续空间里各坐标未必相邻耦合，逐维等概率继承比单点切分粒度更细。
    //    未触发交叉时直接拷贝 p1，不额外消耗掩码随机数。
    if (rng.uniform() < config_.crossover_prob) {
        for (Index j = 0; j < d; ++j) {
            child[j] = (rng.uniform() < 0.5) ? p1[j] : p2[j];
        }
    } else {
        child = p1;
    }

    // 2) 高斯变异：默认 mutation_scale = 1.0 -> p_m = 1/d，每个子代期望只改 1 个坐标。
    //    无论上面有没有交叉，都要经过变异；扰动后立刻折叠反射回 [0,1]。
    const Real pm = config_.mutation_scale / static_cast<Real>(d);
    for (Index j = 0; j < d; ++j) {
        if (rng.uniform() < pm) {
            child[j] = Box::reflect_unit(child[j] + sigma * rng.normal());
        }
    }
    return child;
}

SolveResult GeneticSolver::solve(SolveContext& ctx) {
    Evaluator& ev  = ctx.evaluator;
    Rng&       rng = ctx.rng;
    const Index d  = ctx.start.size();

    const std::size_t budget = ev.budget();
    if (ev.remaining() == 0) return detail::make_result(ctx);

    const std::size_t P = config_.population;
    const std::size_t E = config_.elite_count;

    // 阶段 1：初始化种群
    // 0 号个体固定用共享起点 u0，与另外两种算法保持配对起点一致；
    // 其余 min(P, budget) - 1 个个体在 [0,1)^d 内均匀采样。
    std::vector<Individual> parents;
    parents.reserve(P);

    parents.push_back(Individual{ctx.start, ev.evaluate(ctx.start)});

    const std::size_t init_count = std::min(P, budget);
    for (std::size_t i = 1; i < init_count; ++i) {
        Vector u = detail::sample_unit(rng, d);
        const Real f = ev.evaluate(u);
        parents.push_back(Individual{std::move(u), f});
    }

    // 小预算（budget < P）时初始化阶段就已经把预算吃光，直接结束
    if (init_count < P) return detail::make_result(ctx);

    // 阶段 2：代际演化
    // 正式配置（B=10000, P=64, E=2）下：
    // 初始化 64 次 + 160 个完整代（每代 62 个新子代，共 9920 次）+ 尾批 16 个子代 = 10000 次。
    std::vector<Individual> offspring;
    offspring.reserve(P);

    const std::size_t full_children = P - E;

    while (true) {
        const std::size_t n = ev.used();
        if (n >= budget) break;

        // 变异步长按“已消耗评价数”而非“代数”计算进度，换用不同种群规模时衰减曲线仍然可比
        const Real progress = static_cast<Real>(n - P) /
                              static_cast<Real>(std::max<std::size_t>(1, budget - P));
        const Real sigma = detail::geometric(config_.sigma0, config_.sigma_final, progress);

        // 最后一轮剩余预算不足一整代时截断为尾批，绝不超预算
        const std::size_t child_count = std::min(full_children, budget - n);

        // 2.1 精英保留：因为目标函数是纯函数且 u 不变，直接复用缓存的 f，不花预算
        offspring.clear();
        if (E > 0) {
            const std::vector<Index> elites = select_elites(parents, E);
            for (const Index idx : elites) {
                offspring.push_back(parents[idx]);
            }
        }

        // 2.2 生成并评价新子代（允许 p1 == p2，此时子代退化为单亲变异）
        for (std::size_t i = 0; i < child_count; ++i) {
            const Index p1 = tournament(parents, config_.tournament_size, rng);
            const Index p2 = tournament(parents, config_.tournament_size, rng);
            Vector child = make_child(parents[p1].u, parents[p2].u, sigma, rng);
            const Real f = ev.evaluate(child);
            offspring.push_back(Individual{std::move(child), f});
        }

        // 2.3 换代：完整代直接 O(1) swap 两个种群缓冲；尾批说明预算已耗尽，直接退出
        if (child_count == full_children) {
            parents.swap(offspring);
        } else {
            break;
        }
    }

    return detail::make_result(ctx);
}

} // namespace opt
