"""绘制各题迭代曲线（均值线 + 最小/最大包络带）及十题最终结果总览图。"""
from __future__ import annotations

from pathlib import Path

import matplotlib

matplotlib.use("Agg")  # 必须在 import pyplot 之前切换到无界面后端
import matplotlib.pyplot as plt
import numpy as np

from .curves import stack_curves
from .data import ProblemData
from .schema import (
    ALGORITHMS,
    ALGORITHM_COLOR,
    ALGORITHM_LABEL,
    DEFAULT_DPI,
    FIG_H,
    FIG_W,
)
from .stats import curve_stats, final_stats


def dim_of(data: ProblemData) -> int:
    """从 best_x 推断问题维度 d。"""
    for by_run in data.best_x.values():
        for x in by_run.values():
            return int(x.size)
    return 0


def plot_problem_curve(
    data: ProblemData,
    out_dir: Path,
    *,
    use_log_y: bool = False,
    y_label: str | None = None,
) -> Path:
    """绘制单题三算法的均值迭代曲线与 min/max 阴影带（输出 <Problem>.curve.png）。"""
    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    fig, ax = plt.subplots(figsize=(FIG_W, FIG_H), dpi=DEFAULT_DPI)
    x = np.arange(1, data.budget + 1)

    n_runs = 0
    for algo in ALGORITHMS:
        if algo not in data.trajectories or not data.trajectories[algo]:
            continue
        c = stack_curves(data, algo, data.budget)
        st = curve_stats(c)
        color = ALGORITHM_COLOR[algo]
        n_runs = max(n_runs, c.shape[0])

        # 实线画均值，半透明阴影表示 min–max 范围（同时给出细虚线边界方便辨认极值）
        ax.plot(x, st["mean"], color=color, lw=1.5, label=ALGORITHM_LABEL[algo])
        ax.fill_between(x, st["min"], st["max"], color=color, alpha=0.15, linewidth=0)
        ax.plot(x, st["min"], color=color, lw=0.6, ls="--", alpha=0.55)
        ax.plot(x, st["max"], color=color, lw=0.6, ls=":", alpha=0.55)

    ax.set_xlabel("Number of function evaluations")
    ax.set_ylabel(y_label or "Best objective value")
    ax.set_title(f"{data.name} (d = {dim_of(data)}, {n_runs} runs)")
    if use_log_y:
        ax.set_yscale("log")
    ax.grid(True, which="both", ls=":", lw=0.5, alpha=0.6)
    ax.legend(loc="best", fontsize=9, frameon=False)
    fig.tight_layout()

    path = out_dir / f"{data.name}.curve.png"
    fig.savefig(path)
    plt.close(fig)
    return path


def plot_problem_curve_mean_only(data: ProblemData, out_dir: Path) -> Path:
    """只绘制三条均值曲线（不带 min/max 阴影，输出 <Problem>.mean.png）。"""
    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    fig, ax = plt.subplots(figsize=(FIG_W, FIG_H), dpi=DEFAULT_DPI)
    x = np.arange(1, data.budget + 1)

    n_runs = 0
    for algo in ALGORITHMS:
        if algo not in data.trajectories or not data.trajectories[algo]:
            continue
        c = stack_curves(data, algo, data.budget)
        st = curve_stats(c)
        n_runs = max(n_runs, c.shape[0])
        ax.plot(x, st["mean"], color=ALGORITHM_COLOR[algo], lw=1.6, label=ALGORITHM_LABEL[algo])

    ax.set_xlabel("Number of function evaluations")
    ax.set_ylabel("Mean best objective value")
    ax.set_title(f"{data.name} (d = {dim_of(data)}, {n_runs} runs)")
    ax.grid(True, which="both", ls=":", lw=0.5, alpha=0.6)
    ax.legend(loc="best", fontsize=9, frameon=False)
    fig.tight_layout()

    path = out_dir / f"{data.name}.mean.png"
    fig.savefig(path)
    plt.close(fig)
    return path


def plot_final_comparison(all_data: dict[str, ProblemData], out_dir: Path) -> Path:
    """绘制所有已跑题目的最终均值对比柱状图（误差棒为样本标准差，symlog 纵轴）。"""
    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    names = list(all_data)
    n_prob = len(names)
    n_algo = len(ALGORITHMS)
    width = 0.8 / n_algo
    xpos = np.arange(n_prob)

    fig, ax = plt.subplots(figsize=(11.0, 4.6), dpi=DEFAULT_DPI)
    for k, algo in enumerate(ALGORITHMS):
        means: list[float] = []
        stds: list[float] = []
        for name in names:
            by_run = all_data[name].runs.get(algo, {})
            if not by_run:
                means.append(0.0)
                stds.append(0.0)
                continue
            vals = np.array([float(r["best_f"]) for r in by_run.values()], dtype=np.float64)
            st = final_stats(vals)
            means.append(st["mean"])
            stds.append(st["std"])
        ax.bar(
            xpos + (k - (n_algo - 1) / 2) * width,
            means,
            width,
            yerr=stds,
            capsize=2,
            color=ALGORITHM_COLOR[algo],
            label=ALGORITHM_LABEL[algo],
            alpha=0.85,
        )

    budgets = {d.budget for d in all_data.values()}
    budget_label = str(next(iter(budgets))) if len(budgets) == 1 else "final"
    ax.set_xticks(xpos)
    ax.set_xticklabels(names, rotation=20, ha="right", fontsize=8)
    ax.set_ylabel(f"Best objective value after {budget_label} evaluations")
    ax.set_title("Final Best Objective Value Comparison (mean ± std)")
    # 各题跨度从 -3916 到 +40000+，用 symlog 可同时展示正负值与 0 附近量级
    ax.set_yscale("symlog", linthresh=1.0)
    ax.grid(True, axis="y", ls=":", lw=0.5, alpha=0.6)
    ax.legend(frameon=False, fontsize=9)
    fig.tight_layout()

    path = out_dir / "summary_best.png"
    fig.savefig(path)
    plt.close(fig)
    return path


def plot_all(all_data: dict[str, ProblemData], out_dir: Path) -> list[Path]:
    """为 all_data 中所有问题生成迭代曲线图与总览柱状图。"""
    paths = [plot_problem_curve(d, out_dir) for d in all_data.values()]
    paths.append(plot_final_comparison(all_data, out_dir))
    return paths
