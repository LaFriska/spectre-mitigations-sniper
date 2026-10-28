#!/usr/bin/env python3

import matplotlib.pyplot as plt
import numpy as np

"""
This script is used to generate the plot which displays average performance degradation
over various cache configurations.
"""

STT = [46.99, 47.22, 46.17, 46.02]
STTHint = [2.82, 2.80, 2.80, 2.79]

GROUP_LABELS = ["A (16, 128)", "B (32, 256)", "C (64, 512)", "D (128, 1024)"]
STT_LABEL = "STT"
STTHINT_LABEL = "STTHint"
STT_COLOR = "red"
STTHINT_COLOR = "green"
TITLE = "Comparing STT and STTHint performance over GAP workloads\ngiven various cache configurations"
X_LABEL = "Cache configuration"
Y_LABEL = "Average performance degradation of STT and STTHint over GAP benchmarks"
Y_MAX = 100
SAVE_PATH = "cachevary.png"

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
