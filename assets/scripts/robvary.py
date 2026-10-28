#!/usr/bin/env python3

import matplotlib.pyplot as plt
import numpy as np

"""
This script is used to generate the plot for performance degradation varying the ROB.
"""

STT = [14.86, 33.28, 47.22, 57.31, 59.50]
STTHint = [0.55, 1.66, 2.80, 3.69, 3.83]
GROUP_LABELS = ["A (32, 1)", "B (64, 2)", "C (128, 4)", "D (256, 6)", "E (512, 8)"]

for i in range(len(STT)):
    s=STT[i]
    sh=STTHint[i]
    g=GROUP_LABELS[i]
    print(f"Reduction of {g}: {100*(s-sh)/s}%")

STT_LABEL = "STT"
STTHINT_LABEL = "STTHint"
STT_COLOR = "red"
STTHINT_COLOR = "green"
TITLE = "Comparing STT and STTHint performance over GAP workloads\ngiven various OoO window configurations"
X_LABEL = "ROB size, dispatch/issue width"
Y_LABEL = "Average performance degradation of STT and STTHint over GAP benchmarks"
Y_MAX = 100
SAVE_PATH = "robvary.png"

x = np.arange(len(GROUP_LABELS))
width = 0.35

fig, ax = plt.subplots(figsize=(8, 6))
stt_bars = ax.bar(x - width / 2, STT, width, label=STT_LABEL, color=STT_COLOR)
hint_bars = ax.bar(x + width / 2, STTHint, width, label=STTHINT_LABEL, color=STTHINT_COLOR)

ax.bar_label(stt_bars, fmt="%.2f", padding=2)
ax.bar_label(hint_bars, fmt="%.2f", padding=2)

ax.set_title(TITLE)
ax.set_xlabel(X_LABEL)
ax.set_ylabel(Y_LABEL)
ax.set_xticks(x)
ax.set_xticklabels(GROUP_LABELS)
ax.set_ylim(0, Y_MAX)
ax.legend()
ax.grid(axis="y", alpha=0.3)
ax.set_axisbelow(True)

fig.tight_layout()
if SAVE_PATH:
    fig.savefig(SAVE_PATH, dpi=150)
else:
    plt.show()
