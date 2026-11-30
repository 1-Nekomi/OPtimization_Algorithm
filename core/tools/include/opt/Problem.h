/**
 * @file Problem.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/11/30
 * @brief 提供一个可被求解器识别的问题模板
 */

#pragma once

#include<concepts>
#include<cstdint>
#include<string_view>

#include"opt/Box.h"
#include"opt/Evaluator.h"

namespace opt{

//一个可被任意求解器求解的箱约束最小化问题模板
template <class P>
concept Problem = requires(const Vector& x,Index d){
    {P::name} -> std::convertible_to<std::string_view>;
    {P::id} -> std::convertible_to<std::uint32_t>;
    {P::box(d)} -> std::same_as<Box>;
    {P::evaluate(x)} -> std::convertible_to<Real>;
    {P::reference_value(d)} -> std::convertible_to<Real>;
    {&P::evaluate} -> std::convertible_to<ObjectiveFn>;
};

//获取参考最优点
template <class P>
concept PointwiseProblem = Problem<P> && requires(Index d){
    {P::reference_point(d)} -> std::same_as<Vector>;
};

//获取诊断量
template <class P>
concept DiagnosableProblem = Problem<P> && requires(const Vector& x){
    {P::diagnostics(x)} -> std::same_as<NamedValues>;
};

}// namespace opt