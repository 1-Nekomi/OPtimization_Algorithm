cmake_minimum_required(VERSION 4.4.1)

project(OpAl LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---------- L1/L2：基础设施（不依赖任何具体算法头，避免循环依赖） ----------
add_library(opt_core STATIC
    tools/src/Box.cpp
    tools/src/Rng.cpp
    tools/src/Csv.cpp
    tools/src/Experiment.cpp
)
target_include_directories(opt_core PUBLIC tools/include)
target_compile_features(opt_core PUBLIC cxx_std_20)

# ---------- L3a：零阶优化算法 ----------
add_library(opt_algorithms STATIC
    algorithms/src/RandomSearch.cpp
    algorithms/src/Annealing.cpp
    algorithms/src/Genetic.cpp
)
target_include_directories(opt_algorithms PUBLIC algorithms/include)
target_link_libraries(opt_algorithms PUBLIC opt_core)

# ---------- L3b：十个箱约束测试问题 ----------
set(OPT_PROBLEMS
    SumSquares Rosenbrock DixonPrice Ackley Rastrigin
    Griewank Levy Michalewicz Schwefel StyblinskiTang
)

foreach(problem IN LISTS OPT_PROBLEMS)
    add_library(${problem} STATIC "questions/src/${problem}.cpp")
    target_include_directories(${problem} PUBLIC questions/include)
    # 头文件只暴露 <opt/Problem.h>/<opt/Experiment.h> (PUBLIC opt_core)，
    # 具体算法类型仅在各题 .cpp 包含 Runner.h 时用到 (PRIVATE opt_algorithms)
    target_link_libraries(${problem} PUBLIC opt_core PRIVATE opt_algorithms)
endforeach()

# ---------- L5：Python 扩展模块 ----------
find_package(Python 3.12 REQUIRED COMPONENTS Interpreter Development.Module)

execute_process(
    COMMAND "${Python_EXECUTABLE}" -I -c [=[
import sys
import sysconfig
from pathlib import Path

venv = str(Path(sys.argv[1]).resolve())
print(Path(sysconfig.get_path("purelib", "venv", {"base": venv})).as_posix())
if sys.prefix != sys.base_prefix:
    print(Path(sysconfig.get_path("purelib")).as_posix())
]=] "${CMAKE_CURRENT_SOURCE_DIR}/../.venv"
    OUTPUT_VARIABLE venv_sites
    OUTPUT_STRIP_TRAILING_WHITESPACE
    COMMAND_ERROR_IS_FATAL ANY
)
string(REPLACE "\n" ";" venv_sites "${venv_sites}")
unset(pybind11_DIR CACHE)
find_package(pybind11 CONFIG REQUIRED
    PATHS ${venv_sites}
    PATH_SUFFIXES pybind11/share/cmake/pybind11
    NO_DEFAULT_PATH
)

pybind11_add_module(optbench tools/src/optbench.cpp)
target_link_libraries(optbench PRIVATE
    opt_core
    opt_algorithms
    ${OPT_PROBLEMS}
)
if(MINGW)
    target_link_options(optbench PRIVATE -static)
endif()

install(TARGETS optbench LIBRARY DESTINATION . RUNTIME DESTINATION .)
install(FILES ../scripts/main.py DESTINATION . RENAME optimization_algorithm.py)
