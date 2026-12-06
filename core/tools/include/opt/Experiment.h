/**
 * @file Experiment.h
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/11/30
 * @brief 用于配置实验和记录实验过程中相关数据
 */
#pragma once

#include<chrono>
#include<cstdint>
#include<filesystem>
#include<iostream>
#include<span>
#include<stdexcept>
#include<string>
#include<string_view>
#include<utility>
#include<vector>

#include"opt/Problem.h"
#include"opt/Solver.h"

namespace opt{

//实验参数配置
struct ExperimentConfig{
    std::size_t dimension = 100; //问题维数
    std::size_t budget = 10000; //单词运行的最大评价次数
    std::size_t repeats = 100; //每个（问题x算法）的重复次数
    std::uint64_t master_seed = 20270101ULL;//主种子
    std::filesystem::path output_dir = "results"; //输出根目录
    std::size_t threads = 1; //线程数
    bool write_diagnostics = true;
    bool verbose = true; //是否打印进度到stderr

    /**
     * @brief 从环境变量读取覆盖项
     * @return 覆盖后的实验参数配置
     */
    static ExperimentConfig from_env();
};

//一个检查点上的诊断量（指标名 -> 值）
struct CheckpointDiagnostics{
    Index eval = 0; //检查点评价编号
    NamedValues values; //P::diagnostics(x)的返回值
};

//单次运行的完整记录
struct RunRecord{
    std::string problem;
    std::string algorithm;
    Index run_id = 0;
    std::uint32_t problem_id = 0;
    std::size_t evaluations = 0;
    Real best_f = 0.0;
    Vector best_u;
    Vector best_x;
    double elapsed_ms = 0.0;
    std::vector<TrajectoryPoint> trajectory;
    std::vector<Checkpoint> checkpoints;
    std::vector<CheckpointDiagnostics> diagnostics;
};

//run_problem的汇总，用于打印和调用审计
struct ExperimentSummary{
    std::size_t runs = 0;
    std::size_t evaluations = 0;
    double elapsed_ms = 0.0;
};

/**
 * @brief 运行前校验参数不变量
 * @param[in] records 运行记录
 * @param[in] config 实验参数配置
 */
void validate_records(std::span<const RunRecord> records,const ExperimentConfig& config);

/**
 * @brief 写出环境与随机指纹到results/csv/env.txt
 * @param[in] config 实验参数配置
 */
void write_env_file(const ExperimentConfig& config);

/**
 * @brief 将某一题的全部运行记录转换为4个CSV+env.txt
 * @param[in] config 实验参数配置
 * @param[in] problem  问题名字
 * @param[in] records 实验记录
 */
void write_problem_outputs( const ExperimentConfig& config,
                            std::string_view  problem,
                            std::span<const RunRecord> records);

/**
 * @brief 对一个算法运行指定次数，返回全部实验记录
 * @param[in] config 实验参数配置
 * @param[in] algorithm_name 运行的算法名
 * @param[in] algorithm_id 运行的算法id
 * @return 全部实验记录
 */
template <class P,class S>
std::vector<RunRecord> run_algorithm(const ExperimentConfig& config,
                                     std::string_view algorithm_name,
                                     Index algorithm_id);

namespace detail{

inline Vector make_start(Index d,Rng& start_rng){
    Vector u(d);
    for(Index i = 0;i < d;i++) u[i] = start_rng.uniform();
    return u;
}

} // namespace detail

template <class P, class S>
std::vector<RunRecord> run_algorithm(const ExperimentConfig &config,
                                     std::string_view algorithm_name, 
                                     Index algorithm_id)
{
    static_assert(Problem<P>,"P must satisfy opt::Problem");
    static_assert(Solver<S>,"S must satisfy opt::Solver");

    if(std::string_view(S::name) != algorithm_name){
        throw std::logic_error("run_algorithm: algorithm_name does not match S::name");
    }
    if(config.repeats == 0){
        throw std::invalid_argument("run_algorithm: repeats must be >= 1");
    }

    const Box box = P::box(config.dimension);
    const Index d = config.dimension;
    const std::uint32_t problem_id = P::id;

    std::vector<RunRecord> records;
    records.reserve(config.repeats);

    for(Index run_id = 0;run_id < config.repeats; run_id++){
        const auto run_u32 = static_cast<std::uint32_t>(run_id);
        const auto alg_u32 = static_cast<std::uint32_t>(algorithm_id);

        //两条独立随机流：起点流由 (master_seed, problem_id, run_id) 决定，保证三算法同一次重复起点一致；
        //搜索流额外带入 algorithm_id 且使用独立 tag，防止不同算法或不同 run 之间串流
        Rng start_rng = detail::make_start_rng(config.master_seed,problem_id,run_u32);
        Rng search_rng = detail::make_search_rng(config.master_seed,problem_id,run_u32,alg_u32);
        const Vector u0 = detail::make_start(d,start_rng);

        Evaluator ev(box,&P::evaluate,config.budget,Evaluator::DefaultCheckpoints());
        S solver{};

        SolveResult result;
        const auto t0 = std::chrono::steady_clock::now();
        try{
            SolveContext ctx{ev,search_rng,u0};
            result = solver.solve(ctx);
        } catch(const std::exception& e){
            std::cerr << "[" << P::name << "/" << algorithm_name << "] run" << run_id
                      << "failed: " << e.what() << std::endl;
            throw;
        }
        const auto t1 = std::chrono::steady_clock::now();

        if(ev.used() != result.evaluations || ev.best_f() != result.best_f || ev.best_u() != result.best_u){
            throw std::logic_error("run_algorithm: solver result disagrees with evaluator state");
        }
        if(ev.used() != config.budget){
            throw std::logic_error("run_algorithm: solver did not exhaust the budget (" + std::to_string(ev.used())
                                    + " / " + std::to_string(config.budget) + ")");
        }

        RunRecord rec;
        rec.problem = std::string(P::name);
        rec.algorithm = std::string(algorithm_name);
        rec.run_id = run_id;
        rec.problem_id = problem_id;
        rec.evaluations = ev.used();
        rec.best_f = ev.best_f();
        rec.best_u = ev.best_u();
        rec.best_x = ev.best_x();
        rec.elapsed_ms = std::chrono::duration<double,std::milli>(t1-t0).count();
        rec.trajectory = ev.trajectory();
        rec.checkpoints = ev.checkpoints();

        if(config.write_diagnostics){
            if constexpr (DiagnosableProblem<P>){
                rec.diagnostics.reserve(ev.checkpoints().size());
                for(const Checkpoint& cp : ev.checkpoints()){
                    const Vector x = box.from_unit(cp.best_u);
                    rec.diagnostics.push_back({cp.eval,P::diagnostics(x)});
                }
            }
        }

        records.push_back(std::move(rec));

        if(config.verbose && (run_id % 10 == 0 || run_id + 1 == config.repeats)){
            const RunRecord& last = records.back();
            std::cerr << "[" << P::name << "/" << algorithm_name << "]" << (run_id+1) << "/"
                        << config.repeats
                        << " best=" << last.best_f
                        << " used=" << last.evaluations
                        << " t=" << last.elapsed_ms << "ms" << std::endl;
        }
    }
    return records;
}

} // namespace opt