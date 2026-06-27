#!/usr/bin/env python3
"""Plot precise IPC deltas for GAPBS mitigation results."""

# NOTE: this script is AI-generated, I verified that
# it correctly plots IPC overhead.

from __future__ import annotations

import argparse
import re
from pathlib import Path

import matplotlib.pyplot as plt


BASELINE_MODE = "Baseline"
MITIGATION_MODES = ("DelayExecute", "STTExplicitLoads", "FSAB")

STAT_RE = re.compile(r"^\s*(Instructions|Cycles)\s*\|\s*([0-9]+)\s*$")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=(
            "Recalculate IPC from Instructions/Cycles in sim.out files and plot "
            "mitigation IPC minus Baseline IPC for each benchmark."
        )
    )
    parser.add_argument(
        "--results-dir",
        type=Path,
        default=Path("gapbs_results"),
        help="Directory containing <mode>/<benchmark>/sim.out results.",
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=Path("ipc_overhead.png"),
        help="Path for the generated plot image.",
    )
    parser.add_argument(
        "--dpi",
        type=int,
        default=200,
        help="DPI for the generated plot image.",
    )
    return parser.parse_args()


def precise_ipc(sim_out: Path) -> float:
    stats: dict[str, int] = {}

    with sim_out.open("r", encoding="utf-8") as handle:
        for line in handle:
            match = STAT_RE.match(line)
            if match:
                stats[match.group(1)] = int(match.group(2))
                if "Instructions" in stats and "Cycles" in stats:
                    break

    missing = {"Instructions", "Cycles"} - stats.keys()
    if missing:
        missing_list = ", ".join(sorted(missing))
        raise ValueError(f"{sim_out} is missing required stat(s): {missing_list}")

    cycles = stats["Cycles"]
    if cycles == 0:
        raise ValueError(f"{sim_out} has zero cycles")

    return stats["Instructions"] / cycles


def benchmark_names(results_dir: Path) -> list[str]:
    baseline_dir = results_dir / BASELINE_MODE
    if not baseline_dir.is_dir():
        raise FileNotFoundError(f"Missing baseline directory: {baseline_dir}")

    names = [
        path.name
        for path in baseline_dir.iterdir()
        if path.is_dir() and (path / "sim.out").is_file()
    ]
    if not names:
        raise FileNotFoundError(f"No benchmark sim.out files found in {baseline_dir}")

    return sorted(names)


def ipc_deltas(results_dir: Path, benchmarks: list[str]) -> dict[str, list[float]]:
    deltas = {mode: [] for mode in MITIGATION_MODES}

    for benchmark in benchmarks:
        baseline_ipc = precise_ipc(
            results_dir / BASELINE_MODE / benchmark / "sim.out"
        )

        for mode in MITIGATION_MODES:
            mitigation_path = results_dir / mode / benchmark / "sim.out"
            if not mitigation_path.is_file():
                raise FileNotFoundError(f"Missing result file: {mitigation_path}")
            deltas[mode].append(baseline_ipc - precise_ipc(mitigation_path))

    return deltas


def plot_ipc_deltas(
    benchmarks: list[str], deltas: dict[str, list[float]], output: Path, dpi: int
) -> None:
    x_positions = list(range(len(benchmarks)))
    bar_width = 0.24
    colors = {
        "DelayExecute": "#4C78A8",
        "STTExplicitLoads": "#F58518",
        "FSAB": "#54A24B",
    }

    fig_width = max(8.0, len(benchmarks) * 0.9)
    fig, ax = plt.subplots(figsize=(fig_width, 4.8))

    for index, mode in enumerate(MITIGATION_MODES):
        offsets = [
            x + (index - (len(MITIGATION_MODES) - 1) / 2) * bar_width
            for x in x_positions
        ]
        ax.bar(
            offsets,
            deltas[mode],
            width=bar_width,
            label=mode,
            color=colors[mode],
        )

    ax.axhline(0, color="black", linewidth=0.8)
    ax.set_xticks(x_positions)
    ax.set_xticklabels(benchmarks, rotation=30, ha="right")
    ax.set_ylabel("Precise IPC delta vs Baseline")
    ax.set_xlabel("Benchmark")
    ax.set_title("GAPBS IPC Overhead Relative to Baseline")
    ax.legend(frameon=False)
    ax.grid(axis="y", linestyle="--", linewidth=0.6, alpha=0.35)

    fig.tight_layout()
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=dpi)
    plt.close(fig)


def main() -> None:
    args = parse_args()
    benchmarks = benchmark_names(args.results_dir)
    deltas = ipc_deltas(args.results_dir, benchmarks)
    plot_ipc_deltas(benchmarks, deltas, args.output, args.dpi)
    print(f"Wrote {args.output}")


if __name__ == "__main__":
    main()
