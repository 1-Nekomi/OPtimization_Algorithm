/** 
 * @file RandomSearch.h
 * @author Nekomi
 * @copyright Southwest Jiaotong University 2026/11/21
 * @brief 声明基于全空间均匀抽样的随机搜索算法及其批大小配置
*/

#ifndef _RANDOMSEARCH_H_
#define _RANDOMSEARCH_H_

#include<string_view>
#include<vector>

#include"opt/Rng.h"
#include"opt/Solver.h"

namespace opt{

//随机搜索的配置
struct RandomSearchConfig{
    std::size_t batch = 1;
};

class RandomSearchSolver{
public:
    static constexpr std::string_view name = "RandomSearch";

    /**
     * @brief 用给定配置进行构造
     * @note 不做IO操作，不创建随机引擎
     */
    explicit RandomSearchSolver(RandomSearchConfig config = {});

    /**
     * @brief 跑一次完整的随机搜索
     * @param[in] ctx 评级器、随机引擎、共享起点
     * @return 与ctx.evaluator状态一致的求解结果
     * @post ctx.evaluator.used() == ctx.evaluator.budget() （当budget＞0时）
     */
    SolveResult solve(SolveContext& ctx);

private:
    RandomSearchConfig config_;
};

} //namespace opt

#endif