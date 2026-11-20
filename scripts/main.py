import sys

import optbench


def main() -> int:
    problems = (
        optbench.SumSquares,
        optbench.Rosenbrock,
        optbench.DixonPrice,
        optbench.Ackley,
        optbench.Rastrigin,
        optbench.Griewank,
        optbench.Levy,
        optbench.Michalewicz,
        optbench.Schwefel,
        optbench.StyblinskiTang,
    )

    failed = False
    for problem in problems:
        try:
            problem.start()
        except Exception as error:
            print(f"{problem.__name__}: {error}", file=sys.stderr)
            failed = True
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
