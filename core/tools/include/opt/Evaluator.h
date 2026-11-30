/**
 * @file Evaluator.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University 2026-11-24
 * @brief 评价器和预算，用于保证两条约束：
 *          1.检查目标函数的计算次数
 *          2.检查优化问题的搜索空间
 */

#pragma once

#include<cmath>
#include<limits>
#include<optional>
#include<span>
#include<stdexcept>
#include<string>
#include<vector>
#include<utility>

#include"opt/Box.h"

namespace opt{

//一次评价后的历史最优
struct TrajectoryPoint{
    Index eval; //第几次评价
    Real value; //前eval次评价中最小目标值
};

//在指定评价编号处拷贝的历史最优点
struct Checkpoint{
    Index eval; //触发拷贝的评价编号 (100/1000/5000/10000)
    Vector best_u; //当时归一化最优点
    Real best_f; //当时的最优值
};

//目标函数签名，直接取其地址
using ObjectiveFn = Real(*)(const Vector&);

class BudgetExhausted : public std::logic_error {
public:
    explicit BudgetExhausted(std::size_t budget);
};

class Evaluator{
public:
    /**
     * @brief 构造函数
     * @param[in] box 箱约束的引用
     * @param[in] objective 目标函数指针
     * @param[in] budget 允许的最大评价次数
     * @param[in] checkpoint_at 需要的快照最优点向量的评价编号列表，需升序去重
     * @throw std::invalid_argument objective == null || checkpoint_at非升序
     */
    Evaluator(const Box& box,ObjectiveFn objective,std::size_t budget,
                std::vector<std::size_t> checkpoint_at = DefaultCheckpoints());
    
    static std::vector<std::size_t> DefaultCheckpoints(); // {100,1000,5000,10000}

    /**
     * @brief 评价一个归一化候选点 u ∈ [0,1]^d
     * @param[in] u 空间向量u
     * @throw BudgetExhausted 已用次数 == budget
     * @throw std::invalid_argument u维度不符、含非有限值或者分量不在范围[0,1]
     * @note 严格按照调用顺序计入used();重复点也会计入一次
     */
    Real evaluate(const Vector& u);

    /**
     * @brief 批量评价，等价于按这个顺序逐个调用evaluate()
     * @param[in] candidates 长度为k的候选数组
     * @param[in] values 输出缓冲，长度为k
     * @throw std::invalid_argument 长度不符
     * @throw BudgetExhausted 剩余预算<k
     */
    void evaluate_batch(std::span<const Vector> candidates,std::span<Real> values);

    /**
     * @brief 预算不足时返回std::nullopt
     * @note 仅作测试/探测用
     */
    std::optional<Real> try_evaluate(const Vector& u);
    std::size_t used() const noexcept; //已评价次数
    std::size_t remaining() const noexcept; // budget - used
    std::size_t budget() const noexcept;
    Real best_f() const noexcept; //历史最优值
    const Vector& best_u() const noexcept; //历史最优点，归一化坐标
    Vector best_x() const; //box.from_unit(best_u())，真实坐标

    const std::vector<TrajectoryPoint>& trajectory() const noexcept;
    const std::vector<Checkpoint>& checkpoints() const noexcept;

private:
    const Box* box_;
    ObjectiveFn objective_;
    std::size_t budget_;
    std::size_t used_ = 0;
    Real best_f_ = std::numeric_limits<Real>::infinity();
    Vector best_u_;
    std::vector<TrajectoryPoint> trajectory_;
    std::vector<std::size_t> checkpoint_at_;
    std::size_t next_checkpoint_ = 0;
    std::vector<Checkpoint> checkpoints_;
};

/**
 * 内联实现部分
 */
inline BudgetExhausted::BudgetExhausted(std::size_t budget) : 
        std::logic_error("evaluation budget of" + std::to_string(budget) + "exhausted"){}

inline Evaluator::Evaluator(const Box& box,
                            ObjectiveFn objective,
                            std::size_t budget,
                            std::vector<std::size_t> checkpoints_at):
                            box_(&box),objective_(objective),budget_(budget),checkpoint_at_(std::move(checkpoints_at))
{
    if(box.dim() == 0)
        throw std::invalid_argument("Evaluator: empty box");
    if(objective == nullptr)
        throw std::invalid_argument("Evaluator: null objective");
    
    for(std::size_t i = 0;i < checkpoint_at_.size(); i++){
        if(checkpoint_at_[i] == 0 || (i > 0 && checkpoint_at_[i] <= checkpoint_at_[i-1])){
            throw std::invalid_argument("Evaluator: checkpoints must be >= 1 and strictly increasing");
        }
    }

}

inline std::vector<std::size_t> Evaluator::DefaultCheckpoints(){ return {100,1000,5000,10000}; }

inline Real Evaluator::evaluate(const Vector& u){
    if(used_ >= budget_) throw BudgetExhausted(budget_);

    //归一化坐标防线，检查限定条件
    if(u.size() != box_->dim())
        throw std::invalid_argument("Evaluator: condidate dimension mismatch");
    
    for(Index i = 0;i < u.size();i++){
        if(!(u[i] >= Real(0) && u[i] <= Real(1))){
            //NAN/±inf/越界
            throw std::invalid_argument("Evaluator: candidate u[" + std::to_string(i) + "] out of [0,1]");
        }
    }

    //归一化
    const Vector x = box_->from_unit(u);
    if(!box_->contains(x)){
        throw std::domain_error("Evaluator: mapped point x outside box");
    }

    const Real f = objective_(x);

    //预算
    used_++;

    //非有限值保护
    if(!std::isfinite(f)){
        throw std::domain_error("Evaluator: objective returned non-finite value at eval" + 
                        std::to_string(used_));
    }

    //历史最优当严格小于时才更新
    if(f < best_f_){
        best_f_ = f;
        best_u_ = u;
        trajectory_.push_back({used_,f});
    }

    //检查点快照
    while(next_checkpoint_ < checkpoint_at_.size() &&
            checkpoint_at_[next_checkpoint_] <= used_)
    {
        if(checkpoint_at_[next_checkpoint_] == used_){
            checkpoints_.push_back({used_,best_u_,best_f_});
        }
        next_checkpoint_++;
    }
    return f;
}

inline void Evaluator::evaluate_batch(std::span<const Vector> candidates,std::span<Real> values){
    if(candidates.size() != values.size())
        throw std::invalid_argument("Evaluator: bacth size mismatch");
    
    //整批预检查
    if(candidates.size() > budget_ - used_)
        throw BudgetExhausted(budget_);
    
    for(std::size_t i = 0; i < candidates.size();i++){
        values[i] = evaluate(candidates[i]); //顺序写轨迹
    }
}

inline std::optional<Real> Evaluator::try_evaluate(const Vector& u){
    if(used_ >= budget_) return std::nullopt;
    return evaluate(u);
}

inline std::size_t Evaluator::used() const noexcept { return used_; }
inline std::size_t Evaluator::remaining() const noexcept { return budget_ - used_; }
inline std::size_t Evaluator::budget() const noexcept { return budget_; }
inline Real Evaluator::best_f() const noexcept { return best_f_; }
inline const Vector& Evaluator::best_u() const noexcept { return best_u_; }

inline Vector Evaluator::best_x() const {
    if (best_u_.empty()) return {};// 从未评价过
    return box_->from_unit(best_u_);
}

inline const std::vector<TrajectoryPoint>& Evaluator::trajectory() const noexcept { return trajectory_; }
inline const std::vector<Checkpoint>& Evaluator::checkpoints() const noexcept { return checkpoints_; }

} //namespace opt
