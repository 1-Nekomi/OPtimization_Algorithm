"""CSV 列名、问题/算法顺序与绘图配色常量（全包唯一配置入口）。"""
from __future__ import annotations

# 算法顺序决定图例与表格列序
ALGORITHMS: tuple[str, ...] = ("RandomSearch", "Annealing", "Genetic")

ALGORITHM_LABEL: dict[str, str] = {
    "RandomSearch": "Random Search",
    "Annealing": "Simulated Annealing",
    "Genetic": "Genetic Algorithm",
}

ALGORITHM_COLOR: dict[str, str] = {
    "RandomSearch": "#1f77b4",
    "Annealing": "#d62728",
    "Genetic": "#2ca02c",
}

ALGORITHM_ID: dict[str, int] = {
    "RandomSearch": 0,
    "Annealing": 1,
    "Genetic": 2,
}

# 问题顺序与课程设计 PDF 题面顺序保持一致
PROBLEMS: tuple[str, ...] = (
    "SumSquares",
    "Rosenbrock",
    "DixonPrice",
    "Ackley",
    "Rastrigin",
    "Griewank",
    "Levy",
    "Michalewicz",
    "Schwefel",
    "StyblinskiTang",
)

# 四个 CSV 文件的表头定义
RUN_COLUMNS: tuple[str, ...] = (
    "problem",
    "algorithm",
    "run_id",
    "evaluations",
    "best_f",
    "elapsed_ms",
)
BEST_COLUMNS: tuple[str, ...] = ("problem", "algorithm", "run_id", "x")
TRAJ_COLUMNS: tuple[str, ...] = ("problem", "algorithm", "run_id", "eval", "best_f")
DIAG_COLUMNS: tuple[str, ...] = (
    "problem",
    "algorithm",
    "run_id",
    "eval",
    "metric",
    "value",
)

# 默认图像尺寸与分辨率
DEFAULT_DPI = 200
FIG_W, FIG_H = 7.0, 4.2
