/**
 * @file Runner.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/6
 * @brief 提供算法和问题模板接口
 */
#pragma once

#include<chrono>
#include<iostream>
#include<utility>
#include<vector>

#include"opt/Experiment.h"

#include"RandomSearch.h"
#include"Annealing.h"
#include"Genetic.h"

namespace opt{

/**
 * @brief 问题接口模板
 * @param[in] config 实验配置
 * @return 实验结果的汇总
 */
template<class P>
ExperimentSummary run_problem(const ExperimentConfig& config){
    static_assert(Problem<P>,"P must satisfy opt::Problem");

    const auto t0 = std::chrono::steady_clock::now();

    std::vector<RunRecord> all;
    all.reserve(config.repeats * 3);

    auto append = [&all](std::vector<RunRecord>&& part){
        for(RunRecord& r : part) all.push_back(std::move(r));
    };
    append(run_algorithm<P,RandomSearchSolver>(config,RandomSearchSolver::name,0));
    append(run_algorithm<P,AnnealingSolver>(config,AnnealingSolver::name,1));
    append(run_algorithm<P,GeneticSolver>(config,GeneticSolver::name,2));

    write_problem_outputs(config,P::name,all);

    const auto t1 = std::chrono::steady_clock::now();
    ExperimentSummary summary;
    summary.runs = all.size();
    for(const RunRecord& r : all)summary.evaluations += r.evaluations;
    summary.elapsed_ms = std::chrono::duration<double,std::milli>(t1-t0).count();

    if(config.verbose){
        std::cerr << "[" << P::name << "] done:"  
                    << summary.runs
                    << "runs," << summary.evaluations
                    << "evals," << summary.elapsed_ms << "ms" << std::endl;
    }
    return summary;
}

} // namespace opt