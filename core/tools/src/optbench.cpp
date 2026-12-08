/**
 * @file optbench.cpp
 * @author Nekomi-2026212283
 * @copyright Southwest Jiaotong University@Nekomi
 * @date 2026/12/6
 * @brief 将十道优化问题的 C++ 求解入口通过 pybind11 暴露给 Python
 */

#include <cstddef>
#include <cstdint>
#include <string>

#include <pybind11/pybind11.h>

#include "Ackley.h"
#include "DixonPrice.h"
#include "Griewank.h"
#include "Levy.h"
#include "Michalewicz.h"
#include "Rastrigin.h"
#include "Rosenbrock.h"
#include "Schwefel.h"
#include "StyblinskiTang.h"
#include "SumSquares.h"

namespace {

namespace py = pybind11;

// 为单个问题注册子模块：保留 start() 兼容旧调用，另提供带参数的 run() 给命令行使用。
template <class P>
void bind_problem(py::module_& parent, const char* name) {
    py::module_ sub = parent.def_submodule(name);
    sub.def("start", &P::start, py::call_guard<py::gil_scoped_release>(),
            "Run with default or OPT_* environment config");
    sub.def(
        "run",
        [](std::size_t dim, std::size_t budget, std::size_t repeats,
           std::uint64_t seed, const std::string& outdir,
           bool write_diagnostics, bool verbose) {
            opt::ExperimentConfig cfg;
            cfg.dimension         = dim;
            cfg.budget            = budget;
            cfg.repeats           = repeats;
            cfg.master_seed       = seed;
            cfg.output_dir        = outdir;
            cfg.write_diagnostics = write_diagnostics;
            cfg.verbose           = verbose;
            P::run_experiment(cfg);
        },
        py::call_guard<py::gil_scoped_release>(),
        py::arg("dim") = 100,
        py::arg("budget") = 10000,
        py::arg("repeats") = 100,
        py::arg("seed") = 20270101,
        py::arg("outdir") = "results",
        py::arg("write_diagnostics") = true,
        py::arg("verbose") = true);
}

} // namespace

PYBIND11_MODULE(optbench, module) {
    bind_problem<opt::problems::SumSquares>(module, "SumSquares");
    bind_problem<opt::problems::Rosenbrock>(module, "Rosenbrock");
    bind_problem<opt::problems::DixonPrice>(module, "DixonPrice");
    bind_problem<opt::problems::Ackley>(module, "Ackley");
    bind_problem<opt::problems::Rastrigin>(module, "Rastrigin");
    bind_problem<opt::problems::Griewank>(module, "Griewank");
    bind_problem<opt::problems::Levy>(module, "Levy");
    bind_problem<opt::problems::Michalewicz>(module, "Michalewicz");
    bind_problem<opt::problems::Schwefel>(module, "Schwefel");
    bind_problem<opt::problems::StyblinskiTang>(module, "StyblinskiTang");
}
