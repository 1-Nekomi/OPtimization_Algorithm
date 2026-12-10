"""将无损压缩轨迹前向填充为长度为 budget 的稠密迭代曲线。"""
from __future__ import annotations

import numpy as np

from .data import ProblemData, Trajectory


def densify(traj: Trajectory, budget: int) -> np.ndarray:
    """还原单次运行每次评价后的历史最优值，返回 shape=(budget,) 的数组。

    因为轨迹只记录严格改善点且 evals[0] == 1，把未改善位置填成 +inf 后
    做 np.minimum.accumulate，效果就等价于前向填充。
    """
    if budget <= 0:
        raise ValueError(f"budget must be >= 1, got {budget}")
    if traj.evals.size == 0:
        raise ValueError("empty trajectory")
    if traj.evals[-1] > budget:
        raise ValueError(f"trajectory eval {traj.evals[-1]} exceeds budget {budget}")

    arr = np.full(budget, np.inf, dtype=np.float64)
    arr[traj.evals - 1] = traj.values  # evals 为 1-based，转为 0-based 下标
    return np.minimum.accumulate(arr)


def stack_curves(data: ProblemData, algorithm: str, budget: int | None = None) -> np.ndarray:
    """将某算法全部 run 的稠密曲线按 run_id 升序堆叠为 (n_runs, budget)。"""
    by_run = data.trajectories.get(algorithm, {})
    if not by_run:
        raise ValueError(f"{data.name}: no runs for {algorithm}")
    b = data.budget if budget is None else budget
    rows: list[np.ndarray] = []
    for rid in sorted(by_run):
        traj = by_run[rid]
        if traj.evals[-1] > b:
            mask = traj.evals <= b
            traj = Trajectory(evals=traj.evals[mask], values=traj.values[mask])
        rows.append(densify(traj, b))
    return np.vstack(rows)
