"""从 results/csv/ 读取实验 CSV 并校验跨文件与轨迹一致性。"""
from __future__ import annotations

from collections.abc import Sequence
import csv
from dataclasses import dataclass
from pathlib import Path
import warnings

import numpy as np

from . import schema


@dataclass(slots=True)
class Trajectory:
    """单次运行的压缩历史最优轨迹（只存首点与严格改善点）。"""

    evals: np.ndarray   # shape (k,), int64, 1-based 且严格递增
    values: np.ndarray  # shape (k,), float64, 严格递减


@dataclass(slots=True)
class ProblemData:
    """单个问题的全部实验数据。"""

    name: str
    budget: int
    runs: dict[str, dict[int, dict[str, float | int]]]
    best_x: dict[str, dict[int, np.ndarray]]
    trajectories: dict[str, dict[int, Trajectory]]
    diagnostics: dict[str, dict[int, dict[int, dict[str, float]]]]


def read_csv(path: Path) -> list[dict[str, str]]:
    """读取 CSV 为字典列表；文件不存在时返回空列表。"""
    if not path.exists():
        return []
    with path.open("r", newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def parse_vector(field: str) -> np.ndarray:
    """将空格分隔的向量字符串解析为 float64 一维数组。"""
    if not field or not field.strip():
        return np.empty(0, dtype=np.float64)
    return np.array(field.split(), dtype=np.float64)


def load_problem(csv_dir: Path, problem: str) -> ProblemData:
    """读取某道题的 4 个 CSV，并执行键集合与轨迹 T1–T5 校验。"""
    csv_dir = Path(csv_dir)
    runs_path = csv_dir / f"{problem}.runs.csv"
    run_rows = read_csv(runs_path)
    if not run_rows:
        raise FileNotFoundError(f"missing or empty: {runs_path}")

    # 1) runs.csv（同时防止重复的 (algorithm, run_id) 行）
    runs: dict[str, dict[int, dict[str, float | int]]] = {}
    for row in run_rows:
        algo = row["algorithm"]
        rid = int(row["run_id"])
        algo_runs = runs.setdefault(algo, {})
        if rid in algo_runs:
            raise ValueError(f"{problem}/{algo}/run {rid}: duplicate row in runs.csv")
        algo_runs[rid] = {
            "evaluations": int(row["evaluations"]),
            "best_f": float(row["best_f"]),
            "elapsed_ms": float(row["elapsed_ms"]),
        }

    # 同一道题下各算法的 run_id 集合必须完全对齐，才能做配对比较
    run_id_sets = {algo: set(by_run) for algo, by_run in runs.items()}
    first_set = next(iter(run_id_sets.values()))
    for algo, rset in run_id_sets.items():
        if rset != first_set:
            raise ValueError(f"{problem}/{algo}: run_id set mismatch with other algorithms")

    # 预算从数据本身推断，避免写死 10000 导致小预算测试无法绘图
    all_evals = [int(v["evaluations"]) for by_run in runs.values() for v in by_run.values()]
    min_budget, max_budget = min(all_evals), max(all_evals)
    if min_budget != max_budget:
        warnings.warn(
            f"{problem}: mixed budgets ({min_budget}..{max_budget}); using min={min_budget}",
            stacklevel=2,
        )
    budget = min_budget

    # 2) best.csv（校验键集合与 runs.csv 一一对应）
    best_x: dict[str, dict[int, np.ndarray]] = {a: {} for a in runs}
    for row in read_csv(csv_dir / f"{problem}.best.csv"):
        algo = row["algorithm"]
        rid = int(row["run_id"])
        best_x.setdefault(algo, {})[rid] = parse_vector(row["x"])
    run_keys = {(a, rid) for a, d in runs.items() for rid in d}
    best_keys = {(a, rid) for a, d in best_x.items() for rid in d}
    if best_keys != run_keys:
        raise ValueError(f"{problem}: best.csv keys != runs.csv keys")

    # 3) trajectory.csv
    traj_acc: dict[tuple[str, int], tuple[list[int], list[float]]] = {}
    for row in read_csv(csv_dir / f"{problem}.trajectory.csv"):
        key = (row["algorithm"], int(row["run_id"]))
        ev_list, val_list = traj_acc.setdefault(key, ([], []))
        ev_list.append(int(row["eval"]))
        val_list.append(float(row["best_f"]))

    trajectories: dict[str, dict[int, Trajectory]] = {a: {} for a in runs}
    for (algo, rid), (ev_list, val_list) in traj_acc.items():
        trajectories.setdefault(algo, {})[rid] = Trajectory(
            evals=np.asarray(ev_list, dtype=np.int64),
            values=np.asarray(val_list, dtype=np.float64),
        )

    # 4) diagnostics.csv（可选文件，缺失或只有表头时保持空字典）
    diagnostics: dict[str, dict[int, dict[int, dict[str, float]]]] = {a: {} for a in runs}
    for row in read_csv(csv_dir / f"{problem}.diagnostics.csv"):
        algo = row["algorithm"]
        rid = int(row["run_id"])
        ev_id = int(row["eval"])
        metric = row["metric"]
        diagnostics.setdefault(algo, {}).setdefault(rid, {}).setdefault(ev_id, {})[metric] = float(
            row["value"]
        )

    # 5) 轨迹一致性校验：C++ 侧用 %.17g 写出，读回后末值与 best_f 应严格相等
    for algo, by_run in runs.items():
        for rid, info in by_run.items():
            eval_count = int(info["evaluations"])
            if eval_count == 0:
                continue
            traj = trajectories.get(algo, {}).get(rid)
            if traj is None or traj.evals.size == 0:
                raise ValueError(f"{problem}/{algo}/run {rid}: empty trajectory")
            if traj.evals[0] != 1:
                raise ValueError(f"{problem}/{algo}/run {rid}: trajectory does not start at eval 1")
            if traj.evals[-1] > eval_count:
                raise ValueError(f"{problem}/{algo}/run {rid}: trajectory eval exceeds evaluations")
            if traj.values[-1] != float(info["best_f"]):
                raise ValueError(
                    f"{problem}/{algo}/run {rid}: trajectory tail {traj.values[-1]!r} "
                    f"!= best_f {info['best_f']!r}"
                )
            if np.any(np.diff(traj.evals) <= 0):
                raise ValueError(f"{problem}/{algo}/run {rid}: evals not strictly increasing")
            if np.any(np.diff(traj.values) >= 0):
                raise ValueError(f"{problem}/{algo}/run {rid}: values not strictly decreasing")

    return ProblemData(
        name=problem,
        budget=budget,
        runs=runs,
        best_x=best_x,
        trajectories=trajectories,
        diagnostics=diagnostics,
    )


def load_all(csv_dir: Path, problems: Sequence[str] | None = None) -> dict[str, ProblemData]:
    """按题面顺序读取所有已存在 runs.csv 的问题数据。"""
    csv_dir = Path(csv_dir)
    targets = list(problems) if problems else list(schema.PROBLEMS)
    out: dict[str, ProblemData] = {}
    for name in targets:
        if (csv_dir / f"{name}.runs.csv").exists():
            out[name] = load_problem(csv_dir, name)
    return out
