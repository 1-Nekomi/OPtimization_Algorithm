/**
 * @file Rng.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University 2026-11-23
 * @brief Rng.h中接口的实现
 */

#include"opt/Rng.h"

#include<cmath>
#include<cstdio>
#include<stdexcept>

namespace opt{

Rng::Rng(std::initializer_list<std::uint32_t> seed_words){
    if(seed_words.size() == 0) throw std::invalid_argument("Rng: empty seed words.");
    std::seed_seq sequence(seed_words.begin(),seed_words.end());
    engine_.seed(sequence); //传递具名左值
}

std::mt19937_64& Rng::engine() noexcept{ return engine_; }
const std::mt19937_64 &Rng::engine() const noexcept{ return engine_; }

Real Rng::uniform(){ return uniform01_(engine_); }

Real Rng::uniform(Real a, Real b){
    if(!std::isfinite(a) || !std::isfinite(b) || a >= b || !std::isfinite(b-a)) 
        throw std::invalid_argument("Rng::uniform: require finite a < b.");
    
    return std::uniform_real_distribution<Real> (a,b)(engine_);
}

Real Rng::normal(){ return normal01_(engine_); }

bool Rng::bernoulli(Real p){
    if(!(p >= Real(0) && p <= Real(1))) 
        throw std::invalid_argument("Rng::bernoulli: p out of [0,1].");
    return std::bernoulli_distribution(p)(engine_);
}

Index Rng::index(Index n){
    if(n == 0) throw std::invalid_argument("Rng::index: n must be >= 1.");
    return std::uniform_int_distribution<Index>(0,n-1)(engine_);
}

std::string Rng::fingerprint(){
    std::string s;
    char buf[64];

    /**
     * 三段各用一个新的Rng，每段从流首开始
     */
    const std::initializer_list<std::uint32_t> w = {20270101u,0u,1u,0u,0u,0u};

    {
        Rng probe(w);
        for(int i = 0;i < 5;i++){
            if(i > 0)s.push_back(' ');
            std::snprintf(buf,sizeof(buf),"%.17g",probe.uniform());
            s += buf;  
        }
    }
    s += " | ";
    {
        Rng probe(w);
        for(int i = 0; i < 5;i++){
            if(i > 0)s.push_back(' ');
            std::snprintf(buf,sizeof(buf),"%.17g",probe.normal());
            s += buf;
        }
    }
    s += " | ";
    {
        Rng probe(w);
        for(int i = 0;i < 5;i++){
            if(i > 0)s.push_back(' ');
            std::snprintf(buf,sizeof(buf),"%zu",probe.index(100));
            s += buf;
        }
    }
    return s;
}


} //namespace opt
