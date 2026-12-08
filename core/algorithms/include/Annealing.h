/**
 * @file Annealing.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/6
 * @brief 单链模拟退火求解器（实数编码、归一化空间 [0,1]^d、Metropolis 准则）
 */

#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

#include "opt/Solver.h"

namespace opt {

// 模拟退火配置参数（默认值为 10 题共用的正式实验配方）
struct AnnealingConfig {
    std::size_t calibration_samples = 64;     // 初始温度校准时采样的独立邻居数
    Real        target_accept       = 0.8;    // 校准目标：典型上坡步在初温下的接受概率
    Real        cooling_ratio       = 1e-3;   // 末温与初温之比（T_end / T_0）
    Real        sigma0              = 0.08;   // 初始高斯扰动步长（单位立方尺度，占区间宽度 8%）
    Real        sigma_final         = 0.002;  // 末期高斯扰动步长（占区间宽度 0.2%）
    Real        single_coord_prob   = 0.8;    // d >= dim_threshold 时仅扰动单维的概率
    std::size_t multi_coord_count   = 4;      // 触发多维扰动时同时修改的坐标数
    std::size_t dim_threshold       = 4;      // 启用“1 维或 4 维”稀疏扰动的维度门槛
    Real        fallback_delta      = 1.0;    // 校准样本全平（差值全为 0）时的兜底幅度
};

class AnnealingSolver {
public:
    static constexpr std::string_view name = "Annealing";

    /**
     * @brief 用给定配置构造求解器，非法参数会自动回退到默认值
     * @note 构造阶段不做 I/O，也不持有随机引擎
     */
    explicit AnnealingSolver(AnnealingConfig config = {});

    /**
     * @brief 执行一次完整的模拟退火搜索（初点评价 -> 温度校准 -> 主退火循环）
     * @param[in,out] ctx 评价器、私有随机流与共享起点 u0
     * @return 与 ctx.evaluator 最终状态一致的求解结果
     * @post budget > 0 时恰好消耗全部预算（正式配置下为 1 + 64 + 9935 = 10000）
     */
    SolveResult solve(SolveContext& ctx);

private:
    /**
     * @brief 根据校准阶段的差值序列 f(v) - f(u0) 计算初始温度 T0
     * @param[in] deltas 校准邻居相对起点的目标函数差值
     * @return 严格大于 0 的有限初温 T0
     */
    Real compute_initial_temperature(std::vector<Real> deltas) const;

    /**
     * @brief 在归一化空间中从 base 扰动出一个合法邻居（不调用目标函数）
     * @param[in]     base     当前基准点，要求已在 [0,1]^d 内
     * @param[in]     sigma    当前步的高斯扰动标准差
     * @param[in,out] rng      本次运行的私有随机引擎
     * @param[in,out] scratch  部分 Fisher-Yates 洗牌工作区（长度至少为 d）
     * @param[in,out] selected 存放被选中坐标下标的缓冲（长度至少为 d）
     * @return 经周期折叠反射回到 [0,1]^d 的候选点
     */
    Vector make_neighbor(const Vector& base, Real sigma, Rng& rng,
                         std::vector<Index>& scratch, std::vector<Index>& selected) const;

    AnnealingConfig config_;
};

} // namespace opt
