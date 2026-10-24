#!/usr/bin/env python3

import numpy as np
import matplotlib.pyplot as plt

# Acknowledgement: Writing this code was assisted using AI.

"""
This is my script which generalises histograms with grouped
bars. This is useful to compare results like CPI of different
configurations, mitigations and benchmarks, or cache hit rates.
"""

def plot(categories, bars, data, x_label, y_label, title, colours=None, ylim=None):
    """
    Given a list of categories, and a 2D data list where
    len(data) is the number of bars per category, plot it
    in a grouped histogram. Returns the plot. 
    -  categories: a list containing each group on the x axis (e.g. kernels)
    -  bars: a list containing the name of each bar in a category (e.g. spectre mitigations)
    -  data: 2D list over (c in categories, b in bars). I.e. data[c][b] means height of category c and bar b. 
    -  x_label: label to the x axis.
    -  y_label: label on the y axis.
    -  title: title of the graph.
    Returns the plot.
    """

    if colours == None:
        colours = ["red", "blue", "green", "purple"]

    num_categories = len(categories)
    num_bars = len(bars)
    assert len(data) == num_categories
    
    x = np.arange(num_categories)
    width = 0.8
    bar_width = width / num_bars

    fig, ax = plt.subplots()
    
    for i in range(num_bars):
        bar = bars[i]
        #offset designed so that group centered around each x  
        offset = (i - (num_bars - 1) / 2) * bar_width
        heights = []
        for c in range(num_categories):
            heights.append(data[c][i])
        ax.bar(x + offset, heights, width=bar_width, label=bar, color=colours[i])

        # label any bar that exceeds ylim with its true height
        if ylim != None:
            for c in range(num_categories):
                true_height = heights[c]
                if true_height > ylim:
                    ax.annotate(
                        f"{true_height:.2f}",
                        xy=(x[c] + offset, ylim * 0.99),
                        ha="center",
                        va="top",
                        fontsize=5)

    if ylim != None:
        ax.set_ylim(0, ylim)

    fig.subplots_adjust(top=0.85) 
    ax.set_xticks(x)
    ax.set_xticklabels(categories)
    ax.set_xlabel(x_label)
    ax.set_ylabel(y_label)
    ax.set_title(title)
    ax.legend()
    fig.tight_layout()

    return fig
    
