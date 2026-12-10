"""命令行入口：先调用 C++ 扩展跑优化实验，再由 optlab 统计出表与绘图。"""
from __future__ import annotations

import argparse
from pathlib import Path
import sys
import traceback

# 把 scripts/ 放进搜索路径，避免未重装 editable 包时找不到 optlab
_SCRIPT_DIR = str(Path(__file__).resolve().parent)
if _SCRIPT_DIR not in sys.path:
    sys.path.insert(0, _SCRIPT_DIR)

import numpy as np
import optbench
from optlab import curves, data, plot, schema, stats, tables


def build_parser() -> argparse.ArgumentParser:
    p = argparse.ArgumentParser(description="Zero-order optimization benchmark runner")
    p.add_argument(
        "--problems",
        nargs="+",
        default=None,
        choices=list(schema.PROBLEMS),
        help="要运行的题目列表（默认全部 10 题）",
    )
    p.add_argument("--dim", type=int, default=100, help="问题维度 d（默认 100）")
    p.add_argument("--budget", type=int, default=10000, help="单次最大评价次数（默认 10000）")
    p.add_argument("--repeats", type=int, default=100, help="每题每算法重复次数（默认 100）")
    p.add_argument("--seed", type=int, default=20270101, help="64 位主种子（默认 20270101）")
    p.add_argument("--outdir", type=Path, default=Path("results"), help="输出目录（默认 results）")
    p.add_argument("--skip-run", action="store_true", help="跳过 C++ 求解，仅做统计绘图")
    p.add_argument("--skip-report", action="store_true", help="只做 C++ 求解，不生成图表")
    p.add_argument("--quiet", action="store_true", help="关闭 C++ 侧逐批进度输出")
    return p


def validate_args(args: argparse.Namespace) -> None:
    if args.dim < 1:
        raise ValueError("--dim must be >= 1")
    if args.budget < 1:
        raise ValueError("--budget must be >= 1")
    if args.repeats < 1:
        raise ValueError("--repeats must be >= 1")
    if args.seed < 0:
        raise ValueError("--seed must be >= 0")


def check_consistency(all_data: dict[str, data.ProblemData]) -> None:
    """核对还原曲线与 runs.csv 的自洽性：min <= mean <= max、单调不增、末值均值一致。"""
    for name, d in all_data.items():
        for algo in schema.ALGORITHMS:
            if algo not in d.runs:
                continue
            c = curves.stack_curves(d, algo, d.budget)
            st = stats.curve_stats(c)
            if not (st["min"] <= st["mean"] + 1e-12).all():
                raise ValueError(f"{name}/{algo}: curve min > mean")
            if not (st["mean"] <= st["max"] + 1e-12).all():
                raise ValueError(f"{name}/{algo}: curve mean > max")
            if c.shape[1] > 1 and not (np.diff(st["mean"]) <= 1e-12).all():
                raise ValueError(f"{name}/{algo}: curve mean is not monotone non-increasing")

            vals = np.array([float(r["best_f"]) for r in d.runs[algo].values()], dtype=np.float64)
            final_mean = stats.final_stats(vals)["mean"]
            tol = 1e-9 * max(1.0, abs(final_mean))
            if abs(final_mean - float(st["mean"][-1])) > tol:
                raise ValueError(
                    f"{name}/{algo}: runs mean {final_mean!r} != curve tail {st['mean'][-1]!r}"
                )


def run_experiments(args: argparse.Namespace) -> int:
    failed = False
    for name in (args.problems or list(schema.PROBLEMS)):
        problem = getattr(optbench, name)
        try:
            print(f"[{name}] running ...", file=sys.stderr)
            problem.run(
                args.dim,
                args.budget,
                args.repeats,
                args.seed,
                str(args.outdir),
                True,
                not args.quiet,
            )
        except Exception:
            print(f"[{name}] FAILED", file=sys.stderr)
            traceback.print_exc()
            failed = True
    return int(failed)


def make_report(args: argparse.Namespace) -> int:
    csv_dir = args.outdir / "csv"
    all_data = data.load_all(csv_dir, args.problems)
    if not all_data:
        print(f"no data found in {csv_dir}", file=sys.stderr)
        return 1

    check_consistency(all_data)

    fig_dir = args.outdir / "figures"
    for name, d in all_data.items():
        print(f"[{name}] plotting ...", file=sys.stderr)
        plot.plot_problem_curve(d, fig_dir)
    plot.plot_final_comparison(all_data, fig_dir)

    tab_dir = args.outdir / "tables"
    tab_dir.mkdir(parents=True, exist_ok=True)
    summary_md = tables.summary_table(all_data)
    (tab_dir / "summary.md").write_text(summary_md, encoding="utf-8")
    (tab_dir / "detail.md").write_text(tables.detail_table(all_data), encoding="utf-8")
    (tab_dir / "timing.md").write_text(tables.timing_table(all_data), encoding="utf-8")
    (tab_dir / "summary.tex").write_text(
        tables.summary_latex(all_data, "Final best objective value", "tab:summary"),
        encoding="utf-8",
    )

    print(summary_md)
    return 0


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    validate_args(args)
    rc = 0
    if not args.skip_run:
        rc |= run_experiments(args)
    if rc == 0 and not args.skip_report:
        rc |= make_report(args)
    return rc


if __name__ == "__main__":
    sys.exit(main())
