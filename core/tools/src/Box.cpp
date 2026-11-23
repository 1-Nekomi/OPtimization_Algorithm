/**
 * @file Box.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University 2026/11/22
 * @brief Box.h文件中的接口实现文件
 */

#include"opt/Box.h"
#include"opt/Types.h"

#include<cmath>
#include<stdexcept>
#include<algorithm>
#include<utility>

namespace opt{

Box::Box(Vector lower, Vector upper){
    if(lower.empty() || upper.empty() || lower.size() != upper.size()) 
        throw std::invalid_argument("Invalid Argument!");
    
    for(Index i = 0;i < lower.size(); i++)
        if(!std::isfinite(lower[i]) || !std::isfinite(upper[i]) || lower[i] >= upper[i])
            throw std::invalid_argument("Invalid Argument!");
    
    lower_ = std::move(lower);
    upper_ = std::move(upper);
}

Index Box::dim() const noexcept{ return lower_.size(); }
Real Box::lower(Index i) const noexcept{ return lower_[i]; }
Real Box::upper(Index i) const noexcept{ return upper_[i]; }
Real Box::width(Index i) const noexcept{ return upper_[i] - lower_[i]; }

const Vector& Box::lower_bound() const noexcept{ return lower_; }
const Vector& Box::upper_bound() const noexcept{ return upper_; }

bool Box::contains(const Vector &x) const noexcept{
    if(x.size() != dim())return false;

    for(Index i = 0;i < x.size();i++){
        if(x[i] < lower_[i] || x[i] > upper_[i]) return false;
        else if(!std::isfinite(x[i])) return false; //防止漏过NaN
    }
    
    return true;
}

Vector Box::to_unit(const Vector &x) const{
    if(x.size() != dim()) throw std::invalid_argument("Invalid Argument!");

    Vector u(dim());
    for(Index i = 0;i < x.size();i++){
        u[i] = (x[i] - lower_[i]) / (upper_[i] - lower_[i]);
    }

    return u;
}

Vector Box::from_unit(const Vector &u) const{
    if(u.size() != dim()) throw std::invalid_argument("Invalid Argument!");

    Vector x(dim());
    for(Index i = 0;i < u.size();i++){
        if(u[i] == Real(0)) x[i] = lower_[i];
        else if(u[i] == Real(1)) x[i] = upper_[i];
        else
            x[i] = lower_[i] + (upper_[i] - lower_[i]) * u[i];
    }

    return x;
}

Vector Box::clamp_unit(const Vector &u) const{
    if(u.size() != dim()) throw std::invalid_argument("Invalid Argument!");

    Vector r(u);
    for(Index i = 0;i < u.size();i++){
        if(!std::isfinite(r[i])) throw std::invalid_argument("Invalid agrument!");
        r[i] = std::clamp(r[i],Real(0),Real(1));
    }

    return r;
}

Box Box::uniform(Index dim,Real lower,Real upper){
    return Box(Vector(dim,lower),Vector(dim,upper));
}

Real Box::reflect_unit(Real u) noexcept{
    Real r = u - Real(2)*std::floor(u*Real(0.5));
    r = Real(1) - std::abs(Real(1)-r); // r ∈ [0,1]

    if(r < Real(0)) r = Real(0);
    else if(r > Real(1)) r = Real(1);

    return r;
}

void Box::reflect_unit_inplace(Vector &u) noexcept{
    for(auto& i : u) i = reflect_unit(i);
}

} //namespace opt
