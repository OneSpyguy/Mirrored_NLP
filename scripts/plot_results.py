#!/usr/bin/env python3
"""Plot benchmark CSVs written by bench::TimingTable (include/Benchmark.h).

    python3 scripts/plot_results.py                       # results/timing.csv -> results/*.png
    python3 scripts/plot_results.py results/timing.csv --outdir results

Draws one figure per phase (train, score, ...) with one line per algorithm, on
log-log axes so O(n) shows up as a straight line of slope 1. Any algorithm that
writes rows in the same format (e.g. the Bayes engine) appears automatically.
"""

import argparse
import csv
import os
from collections import defaultdict

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402


def load(path):
    data = defaultdict(lambda: defaultdict(list))  # phase -> algorithm -> [(n, us)]
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            data[row["phase"]][row["algorithm"]].append(
                (int(row["input_tokens"]), float(row["microseconds"]))
            )
    return data


def plot_phase(phase, series, outdir):
    fig, ax = plt.subplots(figsize=(7, 4.5))
    for algo in sorted(series):
        points = sorted(series[algo])
        xs = [p[0] for p in points]
        ys = [p[1] / 1000.0 for p in points]  # microseconds -> milliseconds
        ax.plot(xs, ys, marker="o", linewidth=1.8, markersize=4, label=algo)

    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("Input size (tokens)")
    ax.set_ylabel("Time (ms)")
    ax.set_title(f"{phase.capitalize()} time vs input size")
    ax.grid(True, which="both", linewidth=0.4, alpha=0.5)
    ax.legend(frameon=False)
    fig.tight_layout()

    path = os.path.join(outdir, f"{phase}_time.png")
    fig.savefig(path, dpi=150)
    plt.close(fig)
    return path


def plot_scores(path, outdir):
    """Optional: coverage per document from markov_detect --csv, coloured by truth label."""
    rows = list(csv.DictReader(open(path, newline="")))
    if not rows:
        return None
    colours = {"plagiarized": "#c0392b", "original": "#2471a3", "unknown": "#7f8c8d"}
    from matplotlib.patches import Patch

    fig, ax = plt.subplots(figsize=(7, 4.5))
    # "suspicious-document00003.txt" -> "doc 3" keeps the axis readable
    names = []
    for r in rows:
        stem = r["document"].rsplit(".", 1)[0]
        digits = "".join(ch for ch in stem if ch.isdigit())
        names.append(f"doc {int(digits)}" if digits else stem)
    values = [float(r["coverage"]) for r in rows]
    bars = ax.bar(names, values, color=[colours.get(r["label"], "#7f8c8d") for r in rows])
    for bar, value in zip(bars, values):  # label every bar so 0.00 is still visible
        ax.text(bar.get_x() + bar.get_width() / 2, value + 0.02, f"{value:.2f}", ha="center", fontsize=9)
    ax.set_ylabel("Coverage (share of transitions seen in sources)")
    ax.set_ylim(0, 1.05)
    ax.set_title("Markov chain coverage per suspicious document")
    if len(rows) > 12:
        ax.tick_params(axis="x", rotation=90)
    present = [lab for lab in colours if any(r["label"] == lab for r in rows)]
    ax.legend(handles=[Patch(color=colours[lab], label=lab) for lab in present], frameon=False)
    fig.tight_layout()
    out = os.path.join(outdir, "coverage_by_document.png")
    fig.savefig(out, dpi=150)
    plt.close(fig)
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("csv", nargs="?", default="results/timing.csv")
    parser.add_argument("--outdir", default="results")
    parser.add_argument("--scores", help="per-document CSV from markov_detect --csv")
    args = parser.parse_args()

    os.makedirs(args.outdir, exist_ok=True)
    for phase, series in load(args.csv).items():
        print("wrote", plot_phase(phase, series, args.outdir))
    if args.scores:
        out = plot_scores(args.scores, args.outdir)
        if out:
            print("wrote", out)


if __name__ == "__main__":
    main()
