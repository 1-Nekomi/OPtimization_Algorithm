"""曲线聚合统计、最终目标值统计（无偏样本方差 ddof=1）与命中率分析。"""
from __future__ import annotations

import numpy as np


def curve_stats(curves: np.ndarray) -> dict[str, np.ndarray]:
    """对 (n_runs, budget) 曲线矩阵沿 run 维做逐评价点统计。"""
    return {
        "mean": curves.mean(axis=0),
        "min": curves.min(axis=0),
        "max": curves.max(axis=0),
        "q25": np.percentile(curves, 25, axis=0),
        "q75": np.percentile(curves, 75, axis=0),
    }


def final_stats(values: np.ndarray) -> dict[str, float]:
    """计算一维结果数组的均值、样本方差（分母 n-1）、标准差及分位数。"""
    v = np.asarray(values, dtype=np.float64)
    v = v[np.isfinite(v)]
    n = v.size
    if n == 0:
        return {
            k: float("nan")
            for k in ("mean", "var", "std", "min", "max", "median", "q25", "q75")
        }
    # repeats == 1 时 np.var(ddof=1) 会出 NaN 和 RuntimeWarning，这里显式置 0
    var = float(np.var(v, ddof=1)) if n > 1 else 0.0
    return {
        "mean": float(v.mean()),
        "var": var,
        "std": float(np.sqrt(var)),
        "min": float(v.min()),
        "max": float(v.max()),
        "median": float(np.median(v)),
        "q25": float(np.percentile(v, 25)),
        "q75": float(np.percentile(v, 75)),
    }


def hit_rate(values: np.ndarray, threshold: float) -> float:
    """统计 values <= threshold 的比例。"""
    v = np.asarray(values, dtype=np.float64)
    if v.size == 0:
        return float("nan")
    return float(np.mean(v <= threshold))


def first_hit(curves: np.ndarray, threshold: float) -> dict[str, float]:
    """统计每条曲线首次达到 <= threshold 的比例及命中者的中位评价次数（1-based）。"""
    hit = curves <= threshold
    any_hit = hit.any(axis=1)
    n_hit = int(any_hit.sum())
    if n_hit == 0:
        return {"rate": 0.0, "median_evals": float("nan")}
    # 布尔数组上 argmax 返回第一个 True 的位置
    idx = np.argmax(hit[any_hit], axis=1) + 1
    return {
        "rate": n_hit / curves.shape[0],
        "median_evals": float(np.median(idx)),
    }
