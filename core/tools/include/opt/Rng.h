/**
 * @file Rng.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University 2026/11/21
 * @brief 提供一系列随机数引擎接口，方便随机生成指定数据样本
 */

#pragma once 

#include"opt/Types.h"

#include<cstdint>
#include<initializer_list>
#include<random>
#include<string>

namespace opt{

class Rng{
public:
    /**
     * @brief 用一组32位种子词播种（内部使用std::seed_seq）
     * @param[in] seed_words 长度 >= 1的32位无符号种子词；词序敏感
     * @throw std::invalid_argument seed_words为空
     * @note 使用std::seed_seq多词播种，可将主种子、用途标签、题号、重复号、算法号拆分为独立种子词以隔离随机流
     */
    explicit Rng(std::initializer_list<std::uint32_t> seed_words);
    
    //禁用拷贝
    Rng(const Rng&) = delete; 
    Rng& operator=(const Rng&) = delete;

    //默认移动
    Rng(Rng&&) noexcept = default;
    Rng& operator=(Rng&&) noexcept = default;

    /**
     * @brief 底层引擎访问接口
     * @return 底层64位梅森旋转引擎（std::mt19937_64）的引用或只读引用
     * @note 仅供诊断与环境指纹校验使用，算法代码不得通过本接口绕过分布封装直接消耗引擎
     */
    std::mt19937_64& engine() noexcept;
    const std::mt19937_64& engine() const noexcept;

    /**
     * @brief 均匀分布 [0, 1)
     * @return 位于 [0, 1) 区间内的随机实数
     * @note 在libstdc++下恒定消耗 1 个引擎样本
     */
    Real uniform();

    /**
     * @brief 均匀分布 [a, b)
     * @param[in] a 区间下界（须有限）
     * @param[in] b 区间上界（须有限且满足a < b，且b - a有限）
     * @return 位于 [a, b) 区间内的随机实数
     * @throw std::invalid_argument若a、b非有限或a >= b
     * @note 在libstdc++下恒定消耗1个引擎样本
     */
    Real uniform(Real a, Real b);

    /**
     * @brief 标准正态分布 N(0, 1)
     * @return 服从 N(0, 1) 的随机实数
     * @note 引擎样本消耗量不固定
     */
    Real normal();

    /**
     * @brief 伯努利试验，以概率p返回true
     * @param[in] p 成功概率，须满足p ∈ [0, 1]
     * @return 以概率p返回true，以概率1 - p返回false
     * @throw std::invalid_argument 若p不在 [0, 1] 范围内（含 NaN）
     * @note 在libstdc++下每次恒定消耗1个引擎样本（即使 p == 0 或 p == 1）
     */
    bool bernoulli(Real p);

    /**
     * @brief 均匀整数分布 [0, n)
     * @param[in] n 上界（不含），须满足n >= 1
     * @return 位于{0, 1, ..., n - 1}中的随机整数下标
     * @throw std::invalid_argument 若n == 0
     * @note 在libstdc++下每次消耗1个引擎样本（n == 1 时返回 0，仍消耗 1 个样本）
     */
    Index index(Index n);

    /**
     * @brief 生成当前编译与标准库环境的随机数指纹
     * @return 依次包含5个uniform()、5个normal()、5个index(100)的格式化字符串，三段以 " | " 分隔
     * @note 三段各自使用独立Rng实例并以固定种子词{20270101, 0, 1, 0, 0, 0}从流首采样，
     *       结果写入results/csv/env.txt用于校验跨运行/跨环境复现性
     */
    static std::string fingerprint();

private:
    std::mt19937_64 engine_;
    std::uniform_real_distribution<Real> uniform01_{Real(0),Real(1)};
    std::normal_distribution<Real> normal01_{Real(0),Real(1)};

};

namespace detail{

inline constexpr std::uint32_t kTagStart = 1u;  //用途标签：共享起点流
inline constexpr std::uint32_t kTagSearch = 2u; //用途标签：算法搜索流

/**
 * @brief 构造“共享起点”流的随机引擎，用于生成三种算法共用的初始点u0 ∈ [0, 1)^d
 * @param[in] master     64 位实验主种子
 * @param[in] problem_id 固定题号
 * @param[in] run_id     独立重复运行编号
 * @return 构造完成的共享起点随机引擎
 * @note 种子词固定为 {lo(master), hi(master), kTagStart, problem_id, run_id, 0u}；
 *       同一(problem_id, run_id)下三种算法调用本函数会得到完全相同的随机流，用于配对比较
 */
inline Rng make_start_rng(  std::uint64_t master, 
                            std::uint32_t problem_id,
                            std::uint32_t run_id)
{
    return Rng{
        static_cast<std::uint32_t>(master & 0xFFFFFFFFu),  
        static_cast<std::uint32_t>(master >> 32),
        kTagStart,
        problem_id,
        run_id,
        0u,
    };
}

/**
 * @brief 构造“算法搜索”流的随机引擎，用于各算法在单次运行中的独立随机演化
 * @param[in] master       64 位实验主种子
 * @param[in] problem_id   固定题号
 * @param[in] run_id       独立重复运行编号
 * @param[in] algorithm_id 固定算法编号
 * @return 构造完成的算法搜索随机引擎
 * @note 种子词固定为 {lo(master), hi(master), kTagSearch, problem_id, run_id, algorithm_id}；
 *       通过kTagSearch与algorithm_id将搜索流与共享起点流及其他算法完全隔离
 */                    
inline Rng make_search_rng(std::uint64_t master, 
                    std::uint32_t problem_id, 
                    std::uint32_t run_id, 
                    std::uint32_t algorithm_id)
{
    return Rng{
        static_cast<std::uint32_t>(master & 0xFFFFFFFFu),
        static_cast<std::uint32_t>(master >> 32),
        kTagSearch,
        problem_id,
        run_id,
        algorithm_id,
    };
}


} //namespace detail

} // namespace opt

