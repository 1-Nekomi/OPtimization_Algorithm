/**
 * @file Box.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University 2026/11/21
 * @brief 统一区间信息的来源，并进行归一化映射、箱约束
 */

#pragma once

#include"opt/Types.h"

namespace opt{

class Box{
public:
    Box() = default;

    /**
     * @brief 由逐维度上下界构造
     * @param[in] lower 长度d的下界向量
     * @param[in] upper 长度d的上界向量
     * @throw std::invalid_argument lower.size() != upper.size() || 
     *                              lower.size() == 0 || upper.size() == 0 ||
     *                              存在i -> !(lower[i] < upper[i]) ||
     *                              存在非有限值
     */
    Box(Vector lower, Vector upper);

    /**
     * @brief 获取长度d的维数
     */
    Index dim() const noexcept;

    /**
     * @brief 获取指定向量中对应下标的浮点值
     * @param[in] i 对应下标
     * @return 指定向量中对应下标的浮点值
     */
    Real lower(Index i) const noexcept;
    Real upper(Index i) const noexcept;

    /**
     * @brief 获取上下界对应下标浮点值之差
     * @param[in] i 对应下标
     * @return 上下界对应下标浮点值之差
     */
    Real width(Index i) const noexcept;

    /**
     * @brief 只读模式访问完整的下/上界向量
     * @return 长度d的const引用，指向内部的lower_ / upper_
     * @note 默认构造的Box会返回空向量，引用在Box被销毁前有效
     */
    const Vector& lower_bound() const noexcept;
    const Vector& upper_bound() const noexcept;

    /**
     * @brief x长度等于d且每一维 L_i <= x_i <= U_i
     * @param[in] x x空间向量
     * @return 数据是否合法的信号
     */
    bool contains(const Vector& x) const noexcept;

    /**
     * @brief x空间到u空间的映射 u_i = (x_i - L_i) / (U_i - L_i)
     * @param[in] x x空间向量
     * @return 完成映射后的u空间向量
     * @throw std::invalid_argument x.size() != dim()
     */
    Vector to_unit(const Vector& x) const;

    /**
     * @brief u空间到x空间的映射 x_i = L_i + (U_i - L_i) * u_i
     * @param[in] u u空间向量
     * @return 完成映射后的x空间向量
     * @note 不会检查和裁剪u空间，因此调用方需要保证u已经是合法归一化坐标
     * @throw std::invalid_argument u.size() != dim()
     */
    Vector from_unit(const Vector& u) const;

    /**
     * @brief 逐维裁剪到[0,1]
     * @param[in] u u空间向量
     * @return 裁剪完成后的u空间向量
     * @throw std::invalid_argument u.size() != dim()
     */
    Vector clamp_unit(const Vector& u) const;

    /**
     * @brief 所有维度取同一区间
     * @param[in] dim 维数d，d >= 1
     * @param[in] lower 每维下界
     * @param[in] upper 每维上界
     * @return 一个dim维，所有维度区间相同的Box
     * @throw std::invalid_argument dim == 0 || lower >= upper || 任意一段非有限
     */
    static Box uniform(Index dim,Real lower,Real upper);

    /**
     * @brief 周期2 折叠反射，将任意实数映射到[0,1]
     * @param[in] u 任意实数u
     * @return 返回映射完成后的实数
     */
    static Real reflect_unit(Real u) noexcept;

    /**
     * @brief 逐维进行周期2 折叠反射
     * @param[in] u u空间向量
     */
    static void reflect_unit_inplace(Vector& u) noexcept;

private:
    Vector lower_;
    Vector upper_;
};

} //namespace opt