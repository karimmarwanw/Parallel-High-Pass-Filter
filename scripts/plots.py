#!/usr/bin/env python3
"""plots.py - turn results/raw.csv (from bench.sh) into tables and charts. Owner: Mohammed.

    python3 scripts/plots.py            # uses results/raw.csv
    python3 scripts/plots.py --fake     # makes a fake raw.csv first, to test the script
    python3 scripts/plots.py --image 8000x6000 --k 9   # change the main case of the line charts

Writes into results/:
    times.csv            median of the runs + speedup + efficiency, one row per config
    table.md             main comparison table (markdown, for the report)
    time_vs_workers.png  speedup.png  efficiency.png  time_vs_k.png  speedup_by_size.png

Speedup    S = T_seq / T_parallel  (same image, same k)
Efficiency E = S / workers
Needs only matplotlib (pip3 install matplotlib).
"""
import csv
import os
import random
import sys
from statistics import median

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
RES = os.path.join(ROOT, "results")
RAW = os.path.join(RES, "raw.csv")

# colours: OpenMP blue, MPI orange, sequential / ideal in grey
COL = {"omp": "#257de0", "mpi": "#f47230", "seq": "#666666"}
NAME = {"seq": "Sequential", "omp": "OpenMP", "mpi": "MPI"}
TEXT = "#191919"
plt.rcParams.update({
    "font.size": 10, "axes.edgecolor": "#999999", "axes.labelcolor": TEXT,
    "xtick.color": "#666666", "ytick.color": "#666666", "axes.grid": True,
    "grid.color": "#e5e5e5", "grid.linewidth": 0.8, "axes.spines.top": False,
    "axes.spines.right": False, "lines.linewidth": 2, "lines.markersize": 6,
    "legend.frameon": False, "figure.dpi": 150,
})


def size_name(w, h):
    return f"{w}x{h}"


def make_fake():
    """Fake data shaped like the real thing, only for testing this script."""
    random.seed(1)
    with open(RAW, "w", newline="") as f:
        out = csv.writer(f)
        out.writerow(["mode", "workers", "k", "w", "h", "c", "ms", "run"])
        for w, h in [(512, 512), (2000, 1956), (4000, 3000), (8000, 6000)]:
            for k in (3, 5, 7, 9):
                base = w * h * 3 * k * k * 4e-6
                rows = [("seq", 1)] + [("omp", t) for t in (1, 2, 4, 8)] + [("mpi", p) for p in (1, 2, 4, 8)]
                for mode, p in rows:
                    over = 0 if mode == "seq" else (0.5 if mode == "omp" else 3 + 0.002 * w * h / 1000)
                    par = base * (0.05 + 0.95 / min(p, 6)) + over
                    for r in (1, 2, 3):
                        out.writerow([mode, p, k, w, h, 3, round(par * random.uniform(0.97, 1.08), 2), r])
    print("wrote FAKE", RAW)


def load():
    """Median of the runs for every (mode, workers, k, w, h)."""
    runs = {}
    with open(RAW) as f:
        for r in csv.DictReader(f):
            key = (r["mode"], int(r["workers"]), int(r["k"]), int(r["w"]), int(r["h"]))
            runs.setdefault(key, []).append(float(r["ms"]))
    med = {key: median(v) for key, v in runs.items()}
    rows = []
    for (mode, p, k, w, h), t in sorted(med.items(), key=lambda kv: (kv[0][3] * kv[0][4], kv[0][2], kv[0][0], kv[0][1])):
        tseq = med.get(("seq", 1, k, w, h))
        s = tseq / t if tseq else float("nan")
        rows.append({"mode": mode, "workers": p, "k": k, "w": w, "h": h, "ms": t,
                     "speedup": s, "efficiency": s / p, "runs": len(runs[(mode, p, k, w, h)])})
    return rows


def pick(rows, **want):
    return [r for r in rows if all(r[a] == b for a, b in want.items())]


def save(fig, name):
    fig.tight_layout()
    path = os.path.join(RES, name)
    fig.savefig(path)
    plt.close(fig)
    print("wrote", path)


def line_chart(rows, w, h, k, field, ylabel, title, fname, ideal=None):
    fig, ax = plt.subplots(figsize=(6, 4))
    workers = sorted({r["workers"] for r in rows if r["mode"] != "seq"})
    for mode in ("omp", "mpi"):
        pts = sorted((r["workers"], r[field]) for r in pick(rows, mode=mode, k=k, w=w, h=h))
        if pts:
            xs, ys = zip(*pts)
            ax.plot(xs, ys, "-o", color=COL[mode], label=NAME[mode])
    if field == "ms":
        seq = pick(rows, mode="seq", k=k, w=w, h=h)
        if seq:
            ax.axhline(seq[0]["ms"], color=COL["seq"], ls="--", lw=1.5, label=NAME["seq"])
        ax.set_ylim(bottom=0)
    if ideal == "speedup":
        ax.plot(workers, workers, ":", color=COL["seq"], lw=1.5, label="Ideal (S = p)")
    if ideal == "efficiency":
        ax.axhline(1.0, color=COL["seq"], ls=":", lw=1.5, label="Ideal (E = 1)")
        ax.set_ylim(0, 1.15)
    ax.set_xscale("log", base=2)
    ax.set_xticks(workers)
    ax.set_xticklabels([str(x) for x in workers])
    ax.set_xlabel("Workers (threads for OpenMP, processes for MPI)")
    ax.set_ylabel(ylabel)
    ax.set_title(title, loc="left", color=TEXT)
    ax.legend()
    save(fig, fname)


def time_vs_k(rows, w, h, p):
    fig, ax = plt.subplots(figsize=(6, 4))
    for mode, pp in (("seq", 1), ("omp", p), ("mpi", p)):
        pts = sorted((r["k"], r["ms"]) for r in pick(rows, mode=mode, workers=pp, w=w, h=h))
        if pts:
            xs, ys = zip(*pts)
            label = NAME[mode] if mode == "seq" else f"{NAME[mode]} ({p} workers)"
            ax.plot(xs, ys, "--o" if mode == "seq" else "-o", color=COL[mode], label=label)
    ks = sorted({r["k"] for r in rows})
    ax.set_xticks(ks)
    ax.set_xticklabels([f"{k}x{k}" for k in ks])
    ax.set_ylim(bottom=0)
    ax.set_xlabel("Kernel size")
    ax.set_ylabel("Filter time (ms)")
    ax.set_title(f"Time vs kernel size, {size_name(w, h)} image", loc="left", color=TEXT)
    ax.legend()
    save(fig, "time_vs_k.png")


def speedup_by_size(rows, k, p, fname="speedup_by_size.png"):
    sizes = sorted({(r["w"], r["h"]) for r in rows}, key=lambda s: s[0] * s[1])
    fig, ax = plt.subplots(figsize=(6, 4))
    bw = 0.38
    for i, mode in enumerate(("omp", "mpi")):
        vals = []
        for w, h in sizes:
            r = pick(rows, mode=mode, workers=p, k=k, w=w, h=h)
            vals.append(r[0]["speedup"] if r else 0)
        xs = [j + (i - 0.5) * (bw + 0.02) for j in range(len(sizes))]
        ax.bar(xs, vals, bw, color=COL[mode], label=f"{NAME[mode]} ({p} workers)")
        for x, v in zip(xs, vals):
            ax.annotate(f"{v:.2f}", (x, v), textcoords="offset points", xytext=(0, 3), ha="center", fontsize=8, color=TEXT)
    ax.set_xticks(range(len(sizes)))
    ax.set_xticklabels([size_name(*s) for s in sizes])
    ax.grid(axis="x", visible=False)
    ax.set_xlabel("Image size")
    ax.set_ylabel("Speedup over sequential")
    ax.set_title(f"Speedup by image size, k = {k}", loc="left", color=TEXT)
    ax.set_ylim(0, max(ax.get_ylim()[1], 1) * 1.2)
    ax.legend(loc="upper left", ncol=2)
    save(fig, fname)


def write_tables(rows):
    with open(os.path.join(RES, "times.csv"), "w", newline="") as f:
        out = csv.writer(f)
        out.writerow(["mode", "workers", "k", "w", "h", "median_ms", "speedup", "efficiency", "runs"])
        for r in rows:
            out.writerow([r["mode"], r["workers"], r["k"], r["w"], r["h"], f"{r['ms']:.2f}",
                          f"{r['speedup']:.3f}", f"{r['efficiency']:.3f}", r["runs"]])
    print("wrote", os.path.join(RES, "times.csv"))

    # one markdown table per kernel size: rows = version/workers, columns = image sizes
    sizes = sorted({(r["w"], r["h"]) for r in rows}, key=lambda s: s[0] * s[1])
    configs = sorted({(r["mode"], r["workers"]) for r in rows}, key=lambda c: (("seq", "omp", "mpi").index(c[0]), c[1]))
    lines = []
    for k in sorted({r["k"] for r in rows}):
        lines.append(f"\n### k = {k}: median time in ms (speedup)\n")
        lines.append("| Version | Workers | " + " | ".join(size_name(*s) for s in sizes) + " |")
        lines.append("|---|---|" + "---|" * len(sizes))
        for mode, p in configs:
            cells = []
            for w, h in sizes:
                r = pick(rows, mode=mode, workers=p, k=k, w=w, h=h)
                cells.append(f"{r[0]['ms']:.1f} ({r[0]['speedup']:.2f}x)" if r else "-")
            lines.append(f"| {NAME[mode]} | {p} | " + " | ".join(cells) + " |")
    with open(os.path.join(RES, "table.md"), "w") as f:
        f.write("\n".join(lines).lstrip() + "\n")
    print("wrote", os.path.join(RES, "table.md"))


def arg(name, default):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def main():
    os.makedirs(RES, exist_ok=True)
    if "--fake" in sys.argv:
        make_fake()
    if not os.path.exists(RAW):
        sys.exit(f"{RAW} not found: run bash scripts/bench.sh first (or use --fake)")
    rows = load()
    write_tables(rows)

    # main case for the line charts: 4000x3000 and k = 3 by default (else the largest image / smallest k)
    sizes = {(r["w"], r["h"]) for r in rows}
    ks = sorted({r["k"] for r in rows})
    want = arg("--image", "4000x3000")
    w, h = tuple(map(int, want.split("x")))
    if (w, h) not in sizes:
        w, h = max(sizes, key=lambda s: s[0] * s[1])
    k = int(arg("--k", "3"))
    if k not in ks:
        k = ks[0]
    p = max(r["workers"] for r in rows)
    sz = size_name(w, h)
    line_chart(rows, w, h, k, "ms", "Filter time (ms)", f"Time vs workers, {sz} image, k = {k}", "time_vs_workers.png")
    line_chart(rows, w, h, k, "speedup", "Speedup (T_seq / T_p)", f"Speedup, {sz} image, k = {k}", "speedup.png", ideal="speedup")
    line_chart(rows, w, h, k, "efficiency", "Efficiency (speedup / workers)", f"Efficiency, {sz} image, k = {k}", "efficiency.png", ideal="efficiency")
    time_vs_k(rows, w, h, p)
    speedup_by_size(rows, k, p)
    speedup_by_size(rows, max(ks), p, f"speedup_by_size_k{max(ks)}.png")


if __name__ == "__main__":
    main()
