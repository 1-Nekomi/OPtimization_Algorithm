/**
 * @file Experiment.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026-12-1
 * @brief Experiemnt.h文件中接口的具体实现
 */
#include"opt/Experiment.h"

#include<charconv>
#include<cstdlib>
#include<iostream>
#include<optional>
#include<string>
#include<string_view>

#include"opt/Csv.h"
#include"opt/Rng.h"

namespace opt{

namespace{
    std::optional<std::string> env_opt(const char* key){
        if(const char* v = std::getenv(key); v != nullptr && *v != '\0')
            return std::string{v};
        return std::nullopt;
    }

    std::optional<std::uint64_t> parse_strict_u64(std::string_view s){
        std::uint64_t v = 0;
        const auto [ptr,ec] = std::from_chars(s.data(),s.data() + s.size(),v);
        if(ec != std::errc{} || ptr != s.data() + s.size()) return std::nullopt;
        return v;
    }

    std::size_t env_size(const char* key,std::size_t fallback,bool verbose){
        const auto raw = env_opt(key);
        if(!raw) return fallback;
        if(const auto parsed = parse_strict_u64(*raw); parsed && *parsed >= 1)
            return static_cast<std::size_t>(*parsed);
        if(verbose) std::cerr << "warning: ignore invalid " << key << "=" << *raw << std::endl;
        return fallback;
    }

    std::uint64_t env_u64(const char* key, std::uint64_t fallback, bool verbose) {
        const auto raw = env_opt(key);
        if(!raw) return fallback;
        if(const auto parsed = parse_strict_u64(*raw)) return *parsed;
        if(verbose) std::cerr << "warning: ignoring invalid " << key << "=" << *raw << "\n";
        return fallback;
    }

    bool env_bool(const char* key, bool fallback) {
        const auto raw = env_opt(key);
        if(!raw) return fallback;
        return *raw != "0";
    }
} // namespace
    
ExperimentConfig ExperimentConfig::from_env(){
    ExperimentConfig c;
    c.verbose = env_bool("OPT_VERBOSE",c.verbose);
    c.write_diagnostics = env_bool("OPT_DIAG",c.write_diagnostics);
    c.dimension = env_size("OPT_DIM",c.dimension,c.verbose);
    c.budget = env_size("OPT_BUDGET",c.budget,c.verbose);
    c.repeats = env_size("OPT_REPEATS",c.repeats,c.verbose);
    c.master_seed = env_u64("OPT_SEED",c.master_seed,c.verbose);
    c.threads = env_size("OPT_THREADS",c.threads,c.verbose);
    if(const auto d = env_opt("OPT_OUTDIR")) c.output_dir = *d;
    return c;
}

void write_env_file(const ExperimentConfig &config){
    namespace fs = std::filesystem;
    const fs::path dir = config.output_dir / "csv";
    fs::create_directories(dir);

    std::ofstream out(dir / "env.txt", std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("write_env_file: cannot open env.txt");

    out << "cpp_standard=" << __cplusplus << '\n';
#if defined(__VERSION__)
    out << "compiler=" << __VERSION__ << '\n';
#elif defined(_MSC_VER)
    out << "compiler=MSVC " << _MSC_VER << '\n';
#else
    out << "compiler=unknown\n";
#endif
#if defined(__GLIBCXX__)
    out << "stdlib=libstdc++ " << __GLIBCXX__ << '\n';
#elif defined(_LIBCPP_VERSION)
    out << "stdlib=libc++ " << _LIBCPP_VERSION << '\n';
#elif defined(_MSVC_STL_VERSION)
    out << "stdlib=msvc_stl " << _MSVC_STL_VERSION << '\n';
#else
    out << "stdlib=unknown\n";
#endif
    out << "rng_fingerprint=" << Rng::fingerprint() << '\n';
    out << "dimension=" << config.dimension << '\n';
    out << "budget=" << config.budget << '\n';
    out << "repeats=" << config.repeats << '\n';
    out << "master_seed=" << config.master_seed << '\n';
    out << "threads=" << config.threads << '\n';
}

void validate_records(std::span<const RunRecord> records, const ExperimentConfig& cfg){
    for (const RunRecord& r : records) {
        if (r.evaluations != cfg.budget)
            throw std::runtime_error("budget not exhausted: " + std::to_string(r.evaluations));
        if (cfg.budget == 0) {
            if (!r.trajectory.empty() || !r.best_x.empty())
                throw std::runtime_error("budget=0 must have empty trajectory and best_x");
            continue;
        }
        if (r.trajectory.empty() || r.trajectory.front().eval != 1)
            throw std::runtime_error("trajectory must start at eval 1");
        for (std::size_t i = 1; i < r.trajectory.size(); ++i) {
            if (!(r.trajectory[i - 1].eval < r.trajectory[i].eval))
                throw std::runtime_error("trajectory eval not strictly increasing");
            if (!(r.trajectory[i - 1].value > r.trajectory[i].value))
                throw std::runtime_error("trajectory value not strictly decreasing");
        }
        if (r.trajectory.back().eval > r.evaluations)
            throw std::runtime_error("trajectory eval exceeds evaluations");
        if (r.trajectory.back().value != r.best_f)
            throw std::runtime_error("trajectory tail != best_f");
        if (r.best_x.size() != cfg.dimension)
            throw std::runtime_error("best_x dimension mismatch");
    }
}

void write_problem_outputs(const ExperimentConfig &config, std::string_view problem, std::span<const RunRecord> records){
    validate_records(records, config);

    namespace fs = std::filesystem;
    const fs::path dir = config.output_dir / "csv";
    fs::create_directories(dir);

    write_env_file(config);

    const std::string prefix(problem);

    //runs
    {
        CsvWriter w(dir / (prefix + ".runs.csv"));
        w.write_header({"problem", "algorithm", "run_id",
                        "evaluations", "best_f", "elapsed_ms"});
        for (const RunRecord& r : records) {
            w.write_row({r.problem,
                         r.algorithm,
                         std::to_string(r.run_id),
                         std::to_string(r.evaluations),
                         format_real(r.best_f),
                         format_real(r.elapsed_ms)});
        }
    }

    //best
    {
        CsvWriter w(dir / (prefix + ".best.csv"));
        w.write_header({"problem", "algorithm", "run_id", "x"});
        for (const RunRecord& r : records) {
            std::string xs;
            xs.reserve(r.best_x.size() * 24);
            for (std::size_t i = 0; i < r.best_x.size(); ++i) {
                if (i != 0) xs.push_back(' ');
                xs += format_real(r.best_x[i]);
            }
            w.write_row({r.problem, r.algorithm, std::to_string(r.run_id), xs});
        }
    }

    //trajectory
    {
        CsvWriter w(dir / (prefix + ".trajectory.csv"));
        w.write_header({"problem", "algorithm", "run_id", "eval", "best_f"});
        for (const RunRecord& r : records) {
            for (const TrajectoryPoint& p : r.trajectory) {
                w.write_row({r.problem, r.algorithm, std::to_string(r.run_id),
                             std::to_string(p.eval), format_real(p.value)});
            }
        }
    }

    //diagnostics
    if(config.write_diagnostics) {
        CsvWriter w(dir / (prefix + ".diagnostics.csv"));
        w.write_header({"problem", "algorithm", "run_id", "eval", "metric", "value"});
        for (const RunRecord& r : records) {
            for (const CheckpointDiagnostics& cd : r.diagnostics) {
                for (const NamedValue& nv : cd.values) {
                    w.write_row({r.problem, r.algorithm, std::to_string(r.run_id),
                                 std::to_string(cd.eval), nv.first, format_real(nv.second)});
                }
            }
        }
    }
}

} // namespace opt
