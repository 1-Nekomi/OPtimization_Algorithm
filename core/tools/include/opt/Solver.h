/**
 * @file Solver.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/11/30
 * @brief 定义算法与驱动层之间的接口，方便复用算法求解不同问题
 */
#pragma once

#include<concepts>
#include<string_view>

#include"opt/Evaluator.h"
#include"opt/Rng.h"

namespace opt{

//求解一次所需要的全部外部依赖
struct SolveContext{
    Evaluator& evaluator;//评价入口与计数点
    Rng& rng;//随机引擎，私有，禁止共享
    const Vector& start; //共享起点 u0 ∈ [0,1]^d
};

//算法求解完毕后的返回
struct SolveResult{
    Vector best_u;//历史最优的归一化点
    Real best_f;//历史最优值
    std::size_t evaluations;//实际消耗的评价次数
};

//任何实现三种算法质疑的类均必须满足
template<class S>
concept Solver = requires(S solver,SolveContext& ctx){
    {S::name} -> std::convertible_to<std::string_view>;
    {solver.solve(ctx)} -> std::same_as<SolveResult>;
};

}//namespace opt