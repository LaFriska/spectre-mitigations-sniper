import matplotlib.pyplot as plt
import random


def plot_connected_dots(
    x,
    y_series,
    labels=None,
    colors=None,
    xlabel="X",
    ylabel="Y",
    title="Plot",
    marker="o",
    linestyle="-",
    figsize=(12, 8),
    grid=True,
    save_path=None,
):
    """
    Plot one or multiple lines of dots connected by lines.

    Parameters
    ----------
    x : list or array-like
        Shared x-coordinates for all lines, e.g. [1, 2, 3, 4]
    y_series : list
        Either a single list of y-values (one line), e.g. [1, 3, 4, 5]
        or a list of lists for multiple lines, e.g. [[1,3,4,5], [2,2,3,1]]
    labels : list of str, optional
        Label for each line (used in the legend). Length must match
        number of lines. If None, no legend labels are set.
    colors : list of str, optional
        Color for each line (matplotlib color strings/hex). If None,
        random colors are generated automatically.
    xlabel : str
        Label for the x-axis.
    ylabel : str
        Label for the y-axis.
    title : str
        Plot title.
    marker : str
        Marker style for the dots (default: 'o').
    linestyle : str
        Line style connecting the dots (default: '-').
    figsize : tuple
        Figure size in inches.
    grid : bool
        Whether to show a background grid.
    save_path : str, optional
        If provided, saves the figure to this path instead of/ in
        addition to showing it.

    Returns
    -------
    fig, ax : matplotlib Figure and Axes objects
    """

    # Normalize y_series into a list of lists (support single-line input)
    if len(y_series) == 0:
        raise ValueError("y_series cannot be empty.")
    if not isinstance(y_series[0], (list, tuple)):
        y_series = [y_series]

    num_lines = len(y_series)

    # Validate x length matches each line's length
    for i, y in enumerate(y_series):
        if len(y) != len(x):
            raise ValueError(
                f"Line {i} has {len(y)} y-values but x has {len(x)} values; "
                "they must match."
            )

    # Handle labels
    if labels is None:
        labels = [None] * num_lines
    elif len(labels) != num_lines:
        raise ValueError("Number of labels must match number of lines.")

    # Handle colors (generate random ones if not provided)
    if colors is None:
        colors = [
            "#{:06x}".format(random.randint(0, 0xFFFFFF))
            for _ in range(num_lines)
        ]
    elif len(colors) != num_lines:
        raise ValueError("Number of colors must match number of lines.")

    # Create the plot
    fig, ax = plt.subplots(figsize=figsize)

    for y, label, color in zip(y_series, labels, colors):
        ax.plot(
            x, y,
            marker=marker,
            linestyle=linestyle,
            color=color,
            label=label,
        )

    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel)
    ax.set_title(title)

    if grid:
        ax.grid(True, alpha=0.3)

    # Only show legend if at least one label was provided
    if any(l is not None for l in labels):
        ax.legend()

    fig.tight_layout()


    fig.subplots_adjust(
        top=0.85,      # leave more space at top (default ~0.88-0.9)
        bottom=0.1,    # space at bottom
        left=0.1,      # space on left
        right=0.95,    # space on right
    )

    if save_path:
        fig.savefig(save_path, dpi=150)

    return fig, ax
