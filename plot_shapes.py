"""Plots for the Flat / Soft / Star / Sphere data.

Requirements:  pip install matplotlib numpy
Run:           python plot_shapes.py
"""

from io import BytesIO
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
from PIL import Image          # installed together with matplotlib

# =====================================================================
# SETTINGS - change these
# =====================================================================
FIG_WIDTH = 8              # inches
FIG_HEIGHT = 5             # inches

TITLE_SIZE = 18
AXIS_LABEL_SIZE = 15       # "Score", "Shape", ...
TICK_SIZE = 13             # numbers and names along the axes
LEGEND_SIZE = 12
VALUE_SIZE = 12            # numbers written on bars / heatmap cells

LINE_WIDTH = 2
AXIS_WIDTH = 1.2           # thickness of the axis lines
MARKER_SIZE = 8

Y_LABEL = "Force [N]"
X_LABEL = "Shape"
Y_MIN = 0.0
Y_HEADROOM = 1.10          # y axis goes to (largest value) x this
# Y_MAX and DATA_MAX are set automatically from the data in use_dataset()
Y_MAX = 1.0
DATA_MAX = 1.0

SHOW_TITLES = True
SHOW_GRID = True
INCLUDE_SPHERE = True      # Sphere is all zeros; False hides it

OUTPUT_DIR = Path("plots") # data1 and data2 are made inside this folder
SAVE_FORMAT = "png"        # "png", "pdf" or "svg"
DPI = 300
SHOW_WINDOWS = False        # open the plots on screen after saving

COLORS = {
    "Flat"      : "#4C72B0",
    "Deformable": "#DD8452",
    "Non-convex": "#55A868",
    "Convex"    : "#C44E52",
}

# one color per data point (1-5), used in the main bar chart
POINT_COLORS = ["#08306B", "#2161A8", "#4292C6", "#7FB9DA", "#BDD7EE"]

# =====================================================================
# DATA
# =====================================================================
COLUMNS = ["1", "2", "3", "4", "5"]     # data point numbers

# Each dataset gets its own folder with the same name
DATASETS = {
    "data1": {
        "Flat"      :   [0.7, 0.3, 0.3, 0.4, 0.2],
        "Deformable":   [0.6, 0.8, 0.3, 0.5, 0.8],
        "Non-convex":   [0.4, 0.7, 0.8, 0.5, 0.8],
        "Convex"    :   [0.0, 0.0, 0.0, 0.0, 0.0],
    },
    "data2": {
        "Flat"      :   [0.4, 0.4, 0.7, 0.5, 0.6],
        "Deformable":   [0.9, 1.3, 2.0, 1.6, 2.5],
        "Non-convex":   [5.0, 3.7, 5.0, 3.0, 5.0],
        "Convex"    :   [1.0, 1.5, 1.1, 1.3, 0.7],
    },
}

# Plots from these datasets are stamped "PLACEHOLDER DATA".
# Remove "data2" from this list once you have typed in the real numbers.
PLACEHOLDERS = []


# =====================================================================
# SETUP
# =====================================================================
def use_dataset(name):
    """Make the chosen dataset the one that the plot functions draw."""
    global CURRENT, PANELS, DATA, NAMES, VALUES, MEANS, STDS, SHAPE_COLORS, X
    global Y_MAX, DATA_MAX
    CURRENT = name
    PANELS = {}                  # images for the 3x3 overview
    DATA = {shape: values for shape, values in DATASETS[name].items()
            if INCLUDE_SPHERE or shape != "Sphere"}
    NAMES = list(DATA)
    VALUES = np.array([DATA[n] for n in NAMES])     # rows = shapes
    MEANS = VALUES.mean(axis=1)
    STDS = VALUES.std(axis=1, ddof=1)               # sample standard deviation
    SHAPE_COLORS = [COLORS[n] for n in NAMES]
    X = np.arange(len(NAMES))
    # scales follow the largest value in the data, not a fixed limit
    DATA_MAX = float(VALUES.max())
    Y_MAX = DATA_MAX * Y_HEADROOM


plt.rcParams.update({
    "figure.figsize": (FIG_WIDTH, FIG_HEIGHT),
    "axes.titlesize": TITLE_SIZE,
    "axes.labelsize": AXIS_LABEL_SIZE,
    "xtick.labelsize": TICK_SIZE,
    "ytick.labelsize": TICK_SIZE,
    "legend.fontsize": LEGEND_SIZE,
    "lines.linewidth": LINE_WIDTH,
    "lines.markersize": MARKER_SIZE,
    "axes.linewidth": AXIS_WIDTH,
    "xtick.major.width": AXIS_WIDTH,
    "ytick.major.width": AXIS_WIDTH,
})


def style(ax, title, xlabel=X_LABEL, ylabel=Y_LABEL):
    if SHOW_TITLES:
        ax.set_title(title, pad=12)
    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel)
    ax.set_ylim(Y_MIN, Y_MAX)
    ax.spines[["top", "right"]].set_visible(False)
    if SHOW_GRID:
        ax.grid(axis="y", alpha=0.3)
        ax.set_axisbelow(True)


def save(fig, name):
    folder = OUTPUT_DIR / CURRENT
    folder.mkdir(parents=True, exist_ok=True)
    fig.tight_layout()
    if CURRENT in PLACEHOLDERS:
        fig.text(0.5, 0.5, "PLACEHOLDER DATA", ha="center", va="center",
                 fontsize=36, color="red", alpha=0.3, rotation=25)
    if fig.canvas.manager:
        fig.canvas.manager.set_window_title(f"{CURRENT} - {name}")
    fig.savefig(folder / f"{name}.{SAVE_FORMAT}", dpi=DPI, bbox_inches="tight")
    PANELS[name] = BytesIO()
    fig.savefig(PANELS[name], format="png", dpi=DPI, bbox_inches="tight")


def add_points(ax, positions):
    """Draw the raw values, spread sideways so equal values stay visible."""
    offsets = np.linspace(-0.14, 0.14, VALUES.shape[1])
    for pos, row in zip(positions, VALUES):
        ax.plot(pos + offsets, row, "o", color="black", alpha=0.6,
                clip_on=False, zorder=3)


# =====================================================================
# PLOTS
# =====================================================================
def box_plot():
    fig, ax = plt.subplots()
    boxes = ax.boxplot(
        list(VALUES), positions=X, widths=0.55, patch_artist=True,
        showmeans=True,
        medianprops={"color": "black", "linewidth": LINE_WIDTH},
        meanprops={"marker": "D", "markerfacecolor": "white",
                   "markeredgecolor": "black", "markersize": MARKER_SIZE},
    )
    for patch, color in zip(boxes["boxes"], SHAPE_COLORS):
        patch.set_facecolor(color)
        patch.set_alpha(0.7)
    ax.set_xticks(X, NAMES)
    style(ax, "Box plot (line = median, diamond = mean)")
    save(fig, "01_box")


def bar_chart():
    fig, ax = plt.subplots()
    bars = ax.bar(X, MEANS, color=SHAPE_COLORS)
    ax.bar_label(bars, labels=[f"{m:.2f}" for m in MEANS],
                 padding=3, fontsize=VALUE_SIZE)
    ax.set_xticks(X, NAMES)
    style(ax, "Average per shape")
    save(fig, "04_bar_mean")


def bar_chart_error():
    fig, ax = plt.subplots()
    # error bars are cut off at zero below, since the values are not negative
    errors = [np.minimum(STDS, MEANS), STDS]
    ax.bar(X, MEANS, yerr=errors, capsize=8, color=SHAPE_COLORS, alpha=0.8,
           error_kw={"linewidth": LINE_WIDTH, "capthick": LINE_WIDTH})
    add_points(ax, X)
    ax.set_xticks(X, NAMES)
    style(ax, "Mean ± SD with individual values")
    save(fig, "03_bar_sd_points")


def grouped_bar():
    fig, ax = plt.subplots()
    width = 0.8 / len(COLUMNS)
    for i, point in enumerate(COLUMNS):
        offset = (i - (len(COLUMNS) - 1) / 2) * width
        ax.bar(X + offset, VALUES[:, i], width, label=point,
               color=POINT_COLORS[i], edgecolor="white")
    ax.set_xticks(X, NAMES)
    style(ax, "All values per shape")
    ax.legend(title="Data point", title_fontsize=LEGEND_SIZE,
              loc="upper left", bbox_to_anchor=(1.0, 1.0), frameon=False)
    save(fig, "02_bar")


def line_plot():
    fig, ax = plt.subplots()
    for name in NAMES:
        ax.plot(COLUMNS, DATA[name], marker="o", label=name,
                color=COLORS[name], clip_on=False)
    style(ax, "Values per data point", xlabel="Data point")
    ax.legend(loc="upper left", bbox_to_anchor=(1.0, 1.0), frameon=False)
    save(fig, "05_line")


def strip_plot():
    fig, ax = plt.subplots()
    offsets = np.linspace(-0.14, 0.14, len(COLUMNS))
    for i, name in enumerate(NAMES):
        ax.plot(i + offsets, DATA[name], "o", color=COLORS[name],
                clip_on=False)
        ax.hlines(MEANS[i], i - 0.25, i + 0.25, color="black",
                  linewidth=LINE_WIDTH)
    ax.set_xticks(X, NAMES)
    style(ax, "Individual values (line = mean)")
    save(fig, "06_strip")


def violin_plot():
    fig, ax = plt.subplots()
    parts = ax.violinplot(list(VALUES), positions=X, showmedians=True)
    for body, color in zip(parts["bodies"], SHAPE_COLORS):
        body.set_facecolor(color)
        body.set_alpha(0.6)
    for key in ("cmedians", "cbars", "cmins", "cmaxes"):
        parts[key].set_color("black")
        parts[key].set_linewidth(LINE_WIDTH)
    add_points(ax, X)
    ax.set_xticks(X, NAMES)
    style(ax, "Violin plot")
    save(fig, "07_violin")


def heatmap():
    fig, ax = plt.subplots()
    table = np.column_stack([VALUES, MEANS])
    image = ax.imshow(table, cmap="viridis", vmin=Y_MIN, vmax=DATA_MAX,
                      aspect="auto")
    ax.set_xticks(range(table.shape[1]), COLUMNS + ["Avg"])
    ax.set_yticks(X, NAMES)
    ax.set_xlabel("Data point")
    ax.axvline(len(COLUMNS) - 0.5, color="white", linewidth=5)
    for (row, col), value in np.ndenumerate(table):
        dark = value < (Y_MIN + DATA_MAX) / 2
        ax.text(col, row, f"{value:.2f}", ha="center", va="center",
                fontsize=VALUE_SIZE, color="white" if dark else "black")
    if SHOW_TITLES:
        ax.set_title("Heatmap", pad=12)
    bar = fig.colorbar(image, ax=ax)
    bar.set_label(Y_LABEL, fontsize=AXIS_LABEL_SIZE)
    bar.ax.tick_params(labelsize=TICK_SIZE)
    save(fig, "08_heatmap")


def radar_plot():
    fig, ax = plt.subplots(subplot_kw={"polar": True})
    angles = np.linspace(0, 2 * np.pi, len(COLUMNS), endpoint=False)
    closed = np.append(angles, angles[0])
    for name in NAMES:
        values = DATA[name] + DATA[name][:1]
        ax.plot(closed, values, marker="o", label=name, color=COLORS[name])
        ax.fill(closed, values, color=COLORS[name], alpha=0.1)
    ax.set_xticks(angles, COLUMNS)
    ax.set_xlabel("Data point")
    ax.set_ylim(Y_MIN, Y_MAX)
    if SHOW_TITLES:
        ax.set_title("Radar plot", pad=20)
    ax.legend(loc="upper left", bbox_to_anchor=(1.15, 1.0), frameon=False)
    save(fig, "09_radar")


def comparison_heatmap():
    """Average per shape for every dataset side by side, on one shared scale."""
    names = [n for n in next(iter(DATASETS.values()))
             if INCLUDE_SPHERE or n != "Sphere"]
    sets = list(DATASETS)
    table = np.array([[np.mean(DATASETS[s][n]) for s in sets] for n in names])
    vmax = float(table.max())            # colour scale = largest average

    fig, ax = plt.subplots()
    image = ax.imshow(table, cmap="viridis", vmin=Y_MIN, vmax=vmax,
                      aspect="auto")
    # ax.set_xticks(range(len(sets)), sets)
    ax.set_xticks(range(len(sets)), ["90°", "45°"])
    ax.set_yticks(range(len(names)), names)
    # ax.set_xlabel("Dataset")
    for (row, col), value in np.ndenumerate(table):
        dark = value < (Y_MIN + vmax) / 2
        ax.text(col, row, f"{value:.2f}", ha="center", va="center",
                fontsize=VALUE_SIZE, color="white" if dark else "black")
    if SHOW_TITLES:
        ax.set_title("Average per shape: 90 vs 45 degrees", pad=12)
    bar = fig.colorbar(image, ax=ax)
    # bar.set_label("Average " + Y_LABEL.lower(), fontsize=AXIS_LABEL_SIZE)
    bar.set_label("Average force [N]", fontsize=AXIS_LABEL_SIZE)
    bar.ax.tick_params(labelsize=TICK_SIZE)

    folder = OUTPUT_DIR / "comparison"
    folder.mkdir(parents=True, exist_ok=True)
    fig.tight_layout()
    fig.savefig(folder / f"heatmap_means.{SAVE_FORMAT}", dpi=DPI,
                bbox_inches="tight")


def overview():
    """Stitch the nine plots of the current dataset into one 3x3 image."""
    images = [Image.open(PANELS[name]).convert("RGB")
              for name in sorted(PANELS)]
    width = max(image.width for image in images)
    height = max(image.height for image in images)
    sheet = Image.new("RGB", (3 * width, 3 * height), "white")
    for i, image in enumerate(images):
        row, col = divmod(i, 3)
        # center each plot in its cell
        sheet.paste(image, (col * width + (width - image.width) // 2,
                            row * height + (height - image.height) // 2))
    sheet.save(OUTPUT_DIR / CURRENT / "10_overview.png", dpi=(DPI, DPI))


if __name__ == "__main__":
    for dataset in DATASETS:
        use_dataset(dataset)
        for plot in (box_plot, grouped_bar, bar_chart_error, bar_chart,
                     line_plot, strip_plot, violin_plot, heatmap, radar_plot):
            plot()
        overview()
        print(f"Saved plots to: {(OUTPUT_DIR / dataset).resolve()}")
    comparison_heatmap()
    print(f"Saved comparison to: {(OUTPUT_DIR / 'comparison').resolve()}")
    if SHOW_WINDOWS:
        plt.show()