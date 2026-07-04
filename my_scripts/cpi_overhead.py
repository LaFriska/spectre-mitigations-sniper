#!/usr/bin/env python3

import re
from pathlib import Path

import matplotlib.pyplot as plt


BASELINE_MODE = "Baseline"

MITIGATION_MODES = [
    "DelayExecute",
    "STTExplicitLoads",
    "STTExplicitLoads+FSAB",
]

RESULTS_DIR = Path("gapbs_results")
OUTPUT_FILE = Path("./my_scripts/ipc_overhead.png")
DPI = 200

STAT_RE = re.compile(r"^\s*(Instructions|Cycles)\s*\|\s*([0-9]+)\s*$")


def read_ipc(sim_out_path):
    stats = {}

    with sim_out_path.open("r", encoding="utf-8") as file:
        for line in file:
            match = STAT_RE.match(line)

            if match:
                stat_name = match.group(1)
                stat_value = int(match.group(2))
                stats[stat_name] = stat_value

            if "Instructions" in stats and "Cycles" in stats:
                break

    if "Instructions" not in stats:
        raise ValueError(f"{sim_out_path} is missing Instructions")

    if "Cycles" not in stats:
        raise ValueError(f"{sim_out_path} is missing Cycles")

    if stats["Cycles"] == 0:
        raise ValueError(f"{sim_out_path} has zero cycles")

    return stats["Instructions"] / stats["Cycles"]


def get_benchmark_names():
    baseline_dir = RESULTS_DIR / BASELINE_MODE

    if not baseline_dir.is_dir():
        raise FileNotFoundError(f"Missing baseline directory: {baseline_dir}")

    benchmarks = []

    for path in baseline_dir.iterdir():
        sim_out_path = path / "sim.out"

        if path.is_dir() and sim_out_path.is_file():
            benchmarks.append(path.name)

    if not benchmarks:
        raise FileNotFoundError(f"No benchmark sim.out files found in {baseline_dir}")

    benchmarks.sort()
    return benchmarks


def calculate_ipc_deltas(benchmarks):
    deltas = {}

    for mode in MITIGATION_MODES:
        deltas[mode] = []

    for benchmark in benchmarks:
        baseline_path = RESULTS_DIR / BASELINE_MODE / benchmark / "sim.out"
        baseline_ipc = read_ipc(baseline_path)

        for mode in MITIGATION_MODES:
            mitigation_path = RESULTS_DIR / mode / benchmark / "sim.out"

            if not mitigation_path.is_file():
                raise FileNotFoundError(f"Missing result file: {mitigation_path}")

            mitigation_ipc = read_ipc(mitigation_path)
            ipc_delta = baseline_ipc - mitigation_ipc

            deltas[mode].append(ipc_delta * 100) #percentage

    return deltas


def plot_ipc_deltas(benchmarks, deltas):

    colors = {
        "DelayExecute": "#4C78A8",
        "STTExplicitLoads": "#F58518",
        "STTExplicitLoads+FSAB": "#54A24B",
    }

    x_positions = list(range(len(benchmarks)))
    bar_width = 0.24

    fig_width = max(8.0, len(benchmarks) * 0.9)
    fig, ax = plt.subplots(figsize=(fig_width, 4.8))

    for mode_index, mode in enumerate(MITIGATION_MODES):
        offsets = []

        for x in x_positions:
            offset = x + (mode_index - 1) * bar_width
            offsets.append(offset)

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

    ax.set_ylabel("CPI overhead compared to baseline (%)")
    ax.set_xlabel("Benchmark")
    ax.set_title("GAPBS CPI Overhead Relative to Baseline")

    ax.legend(frameon=False)
    ax.grid(axis="y", linestyle="--", linewidth=0.6, alpha=0.35)

    fig.tight_layout()

    OUTPUT_FILE.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(OUTPUT_FILE, dpi=DPI)
    plt.close(fig)


def main():
    benchmarks = get_benchmark_names()
    deltas = calculate_ipc_deltas(benchmarks)
    plot_ipc_deltas(benchmarks, deltas)

    print(f"Wrote {OUTPUT_FILE}")


if __name__ == "__main__":
    main()
