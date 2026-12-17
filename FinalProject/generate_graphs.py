# ChatGPT was used to create this file for graph generation only

from pathlib import Path
import csv

import matplotlib.pyplot as plt
import numpy as np


# Output folder and plot settings
OUT = Path(__file__).resolve().parent / "results"

plt.rcParams.update({
    "font.size": 12,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "figure.dpi": 150,
})


# -------------------- Recorded experiment data --------------------
# Runtimes: milliseconds per full pass over 472 validation windows.
# Node visits: average points examined per query, from a separate run.
EXPERIMENTS = {
    "dataset_size": {
        "xlabel": "Training points (N)",
        "x": [16, 32, 64, 128, 256, 512, 708],
        "brute_ms": [0.135401, 0.196975, 0.336339, 0.66412,
                     0.709655, 1.23474, 1.61504],
        "kd_ms": [0.11681, 0.149917, 0.182681, 0.221871,
                  0.279154, 0.360642, 0.489856],
        "accuracy": [91.9492, 100, 100, 100, 100, 100, 100],
        "kd_visits": [9.39831, 13.6229, 18.5678, 27.3814,
                      36.0445, 50.2775, 56.0466],
        "settings": "K = 3; D = 4",
    },
    "neighbor_count": {
        "xlabel": "Neighbors (K)",
        "x": [1, 3, 5, 7, 11],
        "brute_ms": [1.52211, 1.75012, 1.85025, 2.18865, 2.77303],
        "kd_ms": [0.279086, 0.469835, 0.525037, 0.669301, 0.962635],
        "accuracy": [100] * 5,
        "kd_visits": [46.786, 56.0466, 61.7182, 67.2733, 81.8432],
        "settings": "N = 708; D = 4",
    },
    "dimensionality": {
        "xlabel": "Feature dimensions (D)",
        "x": [2, 4, 6, 10, 18],
        "brute_ms": [1.50325, 1.72143, 2.04722, 2.37366, 3.51582],
        "kd_ms": [0.249782, 0.413685, 0.716781, 0.9436, 1.40762],
        "accuracy": [100] * 5,
        "kd_visits": [33.7246, 56.0466, 88.7924, 118.197, 139.036],
        "settings": "N = 708; K = 3",
    },
}

# Final held-out 3 HP evaluation (actual rows, predicted columns).
LABELS = ["Healthy", "Inner race", "Outer race", "Ball fault"]
CONFUSION = np.array([
    [118, 0,   0,   0],
    [0,   118, 0,   0],
    [0,   0,   119, 0],
    [2,   0,   0,   117],
])
HELDOUT_TIMES = [1.51072, 0.24017]
TREE_BUILD_MS = 1.0784
HELDOUT_TRIALS = 1000


# -------------------- Graph helpers --------------------
def save_graph(fig, filename):
    fig.tight_layout()
    fig.savefig(OUT / filename, dpi=300)
    plt.close(fig)


def plot_comparison(x, brute, kd, xlabel, ylabel, title, filename, subtitle):
    """Compare brute force and KD tree using consistent styling."""
    fig, ax = plt.subplots(figsize=(8, 4.6))
    ax.plot(x, brute, "o-", label="Brute force", linewidth=2)
    ax.plot(x, kd, "s-", label="KD tree", linewidth=2)
    ax.set(xlabel=xlabel, ylabel=ylabel, ylim=(0, None), xticks=x)
    ax.set_title(title, loc="left", fontweight="bold", pad=19)
    ax.text(0, 1.015, subtitle, transform=ax.transAxes, fontsize=10)
    ax.grid(axis="y", alpha=0.25)
    ax.legend(frameon=False)
    save_graph(fig, filename)


def plot_experiments():
    """Create runtime and node-visit graphs for each experiment."""
    for name, data in EXPERIMENTS.items():
        x = data["x"]
        xlabel = data["xlabel"]
        settings = data["settings"]

        plot_comparison(
            x, data["brute_ms"], data["kd_ms"], xlabel,
            "Search time (ms)", "Search runtime vs. " + xlabel,
            name + ".png", settings + " | 472 validation windows; 100 trials",
        )

        # Brute force examines every training point for every query.
        brute_visits = x if name == "dataset_size" else [708] * len(x)
        plot_comparison(
            x, brute_visits, data["kd_visits"], xlabel,
            "Average points examined per query", "Node visits vs. " + xlabel,
            "nodes_" + name + ".png", settings + " | 472 validation windows",
        )


def plot_confusion_matrix():
    """Show the final classification results for the unseen 3 HP data."""
    correct = int(np.trace(CONFUSION))
    total = int(CONFUSION.sum())
    accuracy = 100 * correct / total

    fig, ax = plt.subplots(figsize=(7, 5.5))
    im = ax.imshow(CONFUSION, cmap="Blues", vmin=0, vmax=119)

    for i in range(len(LABELS)):
        for j in range(len(LABELS)):
            value = CONFUSION[i, j]
            ax.text(j, i, str(value), ha="center", va="center", fontsize=16,
                    color="white" if value > 60 else "black",
                    fontweight="bold" if value > 0 else "normal")

    ax.set(xticks=range(len(LABELS)), yticks=range(len(LABELS)),
           xticklabels=LABELS, yticklabels=LABELS,
           xlabel="Predicted class", ylabel="Actual class")
    ax.set_title(f"Held-out 3 HP classification\n{correct} / {total} correct ({accuracy:.2f}%)",
                 fontweight="bold", pad=12)
    fig.colorbar(im, ax=ax, label="Windows", shrink=0.8)
    save_graph(fig, "heldout_confusion.png")


def plot_heldout_runtime():
    """Compare average search runtimes on the final test data."""
    speedup = HELDOUT_TIMES[0] / HELDOUT_TIMES[1]
    fig, ax = plt.subplots(figsize=(7, 4))
    bars = ax.barh(["Brute force", "KD tree"], HELDOUT_TIMES)
    ax.invert_yaxis()
    ax.bar_label(bars, labels=[f"{v:.3f} ms" for v in HELDOUT_TIMES], padding=5)
    ax.set(xlabel="Search time (ms)", xlim=(0, 1.85))
    ax.set_title(f"Held-out search runtime: {speedup:.2f}× speedup",
                 loc="left", fontweight="bold", pad=20)
    ax.text(0, 1.02, "474 windows; 1,000 trials; K = 3; D = 2",
            transform=ax.transAxes, fontsize=10)
    ax.grid(axis="x", alpha=0.2)
    ax.set_axisbelow(True)
    save_graph(fig, "heldout_runtime.png")


# -------------------- CSV exports --------------------
def save_csv(filename, header, rows):
    with (OUT / filename).open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(header)
        writer.writerows(rows)


def export_results():
    validation_rows = []
    for name, data in EXPERIMENTS.items():
        for x, brute, kd, accuracy in zip(
            data["x"], data["brute_ms"], data["kd_ms"], data["accuracy"]
        ):
            validation_rows.append([name, x, brute, kd, brute / kd, accuracy])

    save_csv("validation_results.csv",
             ["experiment", "parameter", "brute_force_ms", "kd_tree_ms",
              "speedup", "accuracy_percent_both"], validation_rows)

    save_csv("heldout_confusion.csv", ["actual/predicted"] + LABELS,
             [[label, *row] for label, row in zip(LABELS, CONFUSION)])

    correct = int(np.trace(CONFUSION))
    total = int(CONFUSION.sum())
    save_csv("heldout_runtime.csv",
             ["algorithm", "mean_search_ms", "one_time_tree_build_ms",
              "correct", "windows", "trials"],
             [["brute_force", HELDOUT_TIMES[0], "", correct, total, HELDOUT_TRIALS],
              ["kd_tree", HELDOUT_TIMES[1], TREE_BUILD_MS, correct, total, HELDOUT_TRIALS]])

# Plot classification accuracy under different noise levels
def plot_noise_experiment():
    noise_levels = ["Clean", "30 dB", "20 dB", "10 dB", "0 dB"]

    accuracy = [100, 100, 100, 100, 99.7881]

    brute_runtime = [
        1.73572, 1.56158, 1.61207, 1.51132, 1.44792
    ]

    kd_runtime = [
        0.297256, 0.271824, 0.29643, 0.245911, 0.303416
    ]

    # Classification accuracy
    fig, ax = plt.subplots(figsize=(8, 4.6))

    ax.plot(noise_levels, accuracy, 'o-',
            label='Both classifiers', linewidth=2)

    ax.set_xlabel("Signal-to-noise ratio")
    ax.set_ylabel("Classification accuracy (%)")
    ax.set_title("Classification Accuracy vs. Noise")
    ax.set_ylim(99, 100.1)
    ax.grid(alpha=0.3)
    ax.legend()

    fig.tight_layout()
    fig.savefig(OUT / "noise_accuracy.png", dpi=300)
    plt.close(fig)

    # Runtime comparison
    fig, ax = plt.subplots(figsize=(8, 4.6))

    ax.plot(noise_levels, brute_runtime, 'o-',
            label='Brute force', linewidth=2)

    ax.plot(noise_levels, kd_runtime, 's-',
            label='KD tree', linewidth=2)

    ax.set_xlabel("Signal-to-noise ratio")
    ax.set_ylabel("Search time (ms)")
    ax.set_title("Search Runtime vs. Noise")
    ax.set_ylim(bottom=0)
    ax.grid(alpha=0.3)
    ax.legend()

    fig.tight_layout()
    fig.savefig(OUT / "noise_runtime.png", dpi=300)
    plt.close(fig)

    # Export noise experiment results
    with (OUT / "noise_results.csv").open("w", newline="") as f:
        writer = csv.writer(f)

        writer.writerow([
            "noise_level", "accuracy_percent",
            "brute_force_ms", "kd_tree_ms", "speedup"
        ])

        for level, acc, brute, kd in zip(
            noise_levels, accuracy, brute_runtime, kd_runtime
        ):
            writer.writerow([level, acc, brute, kd, brute / kd])


# -------------------- Main program --------------------
def main():
    OUT.mkdir(exist_ok=True)
    plot_experiments()
    plot_confusion_matrix()
    plot_heldout_runtime()
    plot_noise_experiment()
    export_results()

    print(f"Saved graphs and CSV files to {OUT}")

if __name__ == "__main__":
    main()