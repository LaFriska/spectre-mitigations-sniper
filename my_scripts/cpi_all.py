#!/usr/bin/env python3

from pathlib import Path

import matplotlib.pyplot as plt

SETTINGS_TO_PLOT = [
    "Baseline",
    # "STTExplicitLoads+FSAB",
    "STTExplicitLoads",
    "DelayExecute",
]

#leave this empty to plot every benchmark
BENCHMARKS_TO_PLOT = []

RESULTS_DIR_NAMES = ["bgapbs_results", "gapbs_results"]
OUTPUT_FILE_NAME = "cpi_all.png"

CPI_PARTS = [
    "base",
    "rs_full",
    "serial",
    "branch",
    "ifetch",
    "mem-l1d",
    "mem-l2",
    "mem-l3",
    "mem-dram",
    "other",
]

PART_COLORS = {
    "base": "#007BFF",
    "rs_full": "#F58518",
    "serial": "#CC8BD4",
    "branch": "#2AFF0E",
    "ifetch": "#72B7B2",
    "mem-l1d": "#FF5F5F",
    "mem-l2": "#FF0019",
    "mem-l3": "#880000",
    "mem-dram": "#380000",
    "other": "#464646",
}


script_dir = Path(__file__).resolve().parent
repo_dir = script_dir.parent
output_file = script_dir / OUTPUT_FILE_NAME


def find_results_dir():
    for dirname in RESULTS_DIR_NAMES:
        path = repo_dir / dirname
        if path.is_dir():
            return path

    names = ", ".join(RESULTS_DIR_NAMES)
    raise FileNotFoundError("Could not find any results directory: " + names)


def find_cpistat_file(results_dir, setting, benchmark):
    benchmark_dir = results_dir / setting / benchmark
    expected_file = benchmark_dir / (setting + "-cpistat.txt")

    if expected_file.is_file():
        return expected_file

    matches = sorted(benchmark_dir.glob("*-cpistat.txt"))
    if matches:
        return matches[0]

    raise FileNotFoundError("Missing CPI stat file in " + str(benchmark_dir))


def read_cpi_stack(path):
    cpi_stack = {}

    with path.open("r", encoding="utf-8") as handle:
        for line in handle:
            fields = line.split()
            if len(fields) < 3:
                continue

            name = fields[0]
            if name == "CPI" or name == "total":
                continue

            try:
                cpi_stack[name] = float(fields[1])
            except ValueError:
                pass

    return cpi_stack


def find_benchmarks(results_dir):
    if BENCHMARKS_TO_PLOT:
        return BENCHMARKS_TO_PLOT

    benchmarks = set()
    for setting in SETTINGS_TO_PLOT:
        setting_dir = results_dir / setting
        if not setting_dir.is_dir():
            continue

        for path in setting_dir.iterdir():
            if path.is_dir():
                benchmarks.add(path.name)

    if not benchmarks:
        raise FileNotFoundError("No benchmark directories found in " + str(results_dir))

    return sorted(benchmarks)


def collect_cpi_stacks(results_dir, benchmarks):
    cpi_stacks = {}

    for benchmark in benchmarks:
        cpi_stacks[benchmark] = {}

        for setting in SETTINGS_TO_PLOT:
            cpistat_file = find_cpistat_file(results_dir, setting, benchmark)
            cpi_stacks[benchmark][setting] = read_cpi_stack(cpistat_file)

    return cpi_stacks


def plot_cpi_stacks(benchmarks, cpi_stacks):
    bar_width = 0.18
    group_gap = 0.45
    settings_count = len(SETTINGS_TO_PLOT)
    group_width = settings_count * bar_width + group_gap

    fig_width = max(12.0, len(benchmarks) * 1.45)
    fig, ax = plt.subplots(figsize=(fig_width, 6.2), constrained_layout=True)

    x_ticks = []

    for benchmark_index, benchmark in enumerate(benchmarks):
        group_start = benchmark_index * group_width
        group_center = group_start + ((settings_count - 1) * bar_width / 2.0)
        x_ticks.append(group_center)

        for setting_index, setting in enumerate(SETTINGS_TO_PLOT):
            x = group_start + setting_index * bar_width
            bottom = 0.0
            stack = cpi_stacks[benchmark][setting]

            for part in CPI_PARTS:
                value = stack.get(part, 0.0)
                ax.bar(
                    x,
                    value,
                    bar_width,
                    bottom=bottom,
                    color=PART_COLORS.get(part),
                    edgecolor="white",
                    linewidth=0.35,
                )
                bottom += value

    legend_handles = []
    for part in CPI_PARTS:
        handle = plt.Rectangle((0, 0), 1, 1, color=PART_COLORS.get(part))
        legend_handles.append(handle)

    ax.set_title("GAPBS CPI Stacks")
    ax.set_ylabel("Cycles per instruction")
    ax.set_xticks(x_ticks)
    ax.set_xticklabels(benchmarks)
    ax.grid(axis="y", linestyle="--", linewidth=0.6, alpha=0.35)
    ax.legend(
        legend_handles,
        CPI_PARTS,
        frameon=False,
        ncol=1,
        loc="center left",
        bbox_to_anchor=(1.01, 0.5),
    )

    setting_label_y = -0.06
    for benchmark_index, benchmark in enumerate(benchmarks):
        group_start = benchmark_index * group_width

        for setting_index, setting in enumerate(SETTINGS_TO_PLOT):
            x = group_start + setting_index * bar_width
            label = setting.replace("STTExplicitLoads", "STT")
            ax.text(
                x,
                setting_label_y,
                label,
                ha="right",
                va="top",
                rotation=55,
                fontsize=8,
                transform=ax.get_xaxis_transform(),
            )

    ax.margins(x=0.01, y=0.03)

    fig.savefig(
        output_file,
        dpi=200,
        bbox_inches="tight",
        pad_inches=0.04,
    )
    plt.close(fig)


def print_average_cpi_by_setting(benchmarks, cpi_stacks):
    print()
    print("Average CPI by setting:")

    for setting in SETTINGS_TO_PLOT:
        total_cpi = 0.0
        count = 0

        for benchmark in benchmarks:
            stack = cpi_stacks[benchmark][setting]

            cpi = 0.0
            for part in CPI_PARTS:
                cpi += stack.get(part, 0.0)

            total_cpi += cpi
            count += 1

        average_cpi = total_cpi / count
        print(f"  {setting}: {average_cpi:.4f}")

def main():
    results_dir = find_results_dir()
    benchmarks = find_benchmarks(results_dir)
    cpi_stacks = collect_cpi_stacks(results_dir, benchmarks)
    print_average_cpi_by_setting(benchmarks, cpi_stacks)
    plot_cpi_stacks(benchmarks, cpi_stacks)
    print("Wrote " + str(output_file))


if __name__ == "__main__":
    main()
