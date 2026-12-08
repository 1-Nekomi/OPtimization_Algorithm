/**
 * @file Genetic.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/6
 * @brief 实数编码代际遗传算法求解器（锦标赛选择、均匀交叉、高斯变异、精英保留）
 */

#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

#include "opt/Solver.h"

namespace opt {

// 遗传算法配置参数（默认值为 10 题共用的正式实验配方）
struct GeneticConfig {
    std::size_t population      = 64;     // 种群规模 P
    std::size_t elite_count     = 2;      // 每代直接保留到下一代的精英个数 E（要求 E < P）
    std::size_t tournament_size = 3;      // 有放回锦标赛选择的参赛人数 k
    Real        crossover_prob  = 0.9;    // 均匀交叉概率 p_c（1 - p_c 直接复制亲本 p1）
    Real        mutation_scale  = 1.0;    // 变异概率缩放系数，单坐标变异率 p_m = mutation_scale / d
    Real        sigma0          = 0.08;   // 初始高斯变异步长（归一化尺度）
    Real        sigma_final     = 0.005;  // 末期高斯变异步长（略大于退火以维持种群多样性）
};

class GeneticSolver {
public:
    static constexpr std::string_view name = "Genetic";

    /**
     * @brief 用给定配置构造求解器，非法参数会自动修正到安全默认值
     * @note 构造阶段不做 I/O，也不持有随机引擎
     */
    explicit GeneticSolver(GeneticConfig config = {});

    /**
     * @brief 执行一次完整的代际遗传算法搜索
     * @param[in,out] ctx 评价器、私有随机流与共享起点 u0（作为初始种群 0 号个体）
     * @return 与 ctx.evaluator 最终状态一致的求解结果
     * @post budget > 0 时恰好用完预算（正式配置下为 64 + 160 * 62 + 16 = 10000）
     */
    SolveResult solve(SolveContext& ctx);

private:
    // 个体同时缓存归一化坐标和目标值，精英搬运时直接复用 f，不再重复调用目标函数
    struct Individual {
        Vector u;
        Real   f = 0.0;
    };

    /// @brief k 元有放回锦标赛选择，返回胜出个体下标（同分保留先抽到的）
    static Index tournament(const std::vector<Individual>& pop, std::size_t k, Rng& rng);

    /// @brief 选出种群中目标值最小的 count 个下标，同分按下标升序稳定打破并列
    static std::vector<Index> select_elites(const std::vector<Individual>& pop, std::size_t count);

    /// @brief 对两个亲本执行均匀交叉 + 逐坐标高斯变异 + 边界反射，生成 1 个新子代
    Vector make_child(const Vector& p1, const Vector& p2, Real sigma, Rng& rng) const;

    GeneticConfig config_;
};

} // namespace opt
