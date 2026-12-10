"""生成 Markdown 与 LaTeX 汇总表（格式：mean (var)，方差为样本方差 ddof=1）。"""
from __future__ import annotations

import numpy as np

from .data import ProblemData
from .schema import ALGORITHMS, ALGORITHM_LABEL
from .stats import final_stats


def _algo_values(data: ProblemData, algo: str, key: str) -> np.ndarray | None:
    by_run = data.runs.get(algo)
    if not by_run:
        return None
    return np.array([float(by_run[rid][key]) for rid in sorted(by_run)], dtype=np.float64)


def summary_table(all_data: dict[str, ProblemData]) -> str:
    """生成 Markdown 主汇总表，每格为 'mean (var)'。"""
    algos = list(ALGORITHMS)
    lines = [
        "| Problem | " + " | ".join(ALGORITHM_LABEL[a] for a in algos) + " |",
        "|---|" + "---:|" * len(algos),
    ]
    for name, data in all_data.items():
        cells: list[str] = []
        for algo in algos:
            vals = _algo_values(data, algo, "best_f")
            if vals is None:
                cells.append("—")
            else:
                st = final_stats(vals)
                cells.append(f"{st['mean']:.6g} ({st['var']:.3g})")
        lines.append(f"| {name} | " + " | ".join(cells) + " |")
    return "\n".join(lines) + "\n"


def detail_table(all_data: dict[str, ProblemData]) -> str:
    """生成 Markdown 附录详表，每格为 'mean (var) / min / max'。"""
    algos = list(ALGORITHMS)
    lines = [
        "| Problem | " + " | ".join(ALGORITHM_LABEL[a] for a in algos) + " |",
        "|---|" + "---:|" * len(algos),
    ]
    for name, data in all_data.items():
        cells: list[str] = []
        for algo in algos:
            vals = _algo_values(data, algo, "best_f")
            if vals is None:
                cells.append("—")
            else:
                st = final_stats(vals)
                cells.append(
                    f"{st['mean']:.6g} ({st['var']:.3g}) / {st['min']:.6g} / {st['max']:.6g}"
                )
        lines.append(f"| {name} | " + " | ".join(cells) + " |")
    return "\n".join(lines) + "\n"


def timing_table(all_data: dict[str, ProblemData]) -> str:
    """生成单次运行耗时表，每格为中位耗时 (ms) 与四分位距 IQR。"""
    algos = list(ALGORITHMS)
    lines = [
        "| Problem | " + " | ".join(f"{ALGORITHM_LABEL[a]} (ms)" for a in algos) + " |",
        "|---|" + "---:|" * len(algos),
    ]
    for name, data in all_data.items():
        cells: list[str] = []
        for algo in algos:
            vals = _algo_values(data, algo, "elapsed_ms")
            if vals is None:
                cells.append("—")
            else:
                st = final_stats(vals)
                iqr = st["q75"] - st["q25"]
                cells.append(f"{st['median']:.3g} (IQR {iqr:.3g})")
        lines.append(f"| {name} | " + " | ".join(cells) + " |")
    return "\n".join(lines) + "\n"


def summary_latex(all_data: dict[str, ProblemData], caption: str, label: str) -> str:
    """生成 booktabs 风格的 LaTeX 汇总表。"""
    algos = list(ALGORITHMS)
    col_spec = "l" + "r" * len(algos)
    header = "Problem & " + " & ".join(ALGORITHM_LABEL[a] for a in algos) + r" \\"
    lines = [
        r"\begin{table}[htbp]",
        r"\centering",
        f"\\caption{{{caption}}}",
        f"\\label{{{label}}}",
        f"\\begin{{tabular}}{{{col_spec}}}",
        r"\toprule",
        header,
        r"\midrule",
    ]
    for name, data in all_data.items():
        cells: list[str] = []
        for algo in algos:
            vals = _algo_values(data, algo, "best_f")
            if vals is None:
                cells.append("--")
            else:
                st = final_stats(vals)
                cells.append(f"{st['mean']:.6g} ({st['var']:.3g})")
        lines.append(f"{name} & " + " & ".join(cells) + r" \\")
    lines += [r"\bottomrule", r"\end{tabular}", r"\end{table}", ""]
    return "\n".join(lines)
