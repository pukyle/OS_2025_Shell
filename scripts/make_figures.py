"""Regenerate docs/figures/ — run from the repository root.

    python3 scripts/make_figures.py

Schematic figures drawn from the implementation in src/shell.c.
Each is rendered light and dark for GitHub theme switching.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch
from theme import MODES, apply, save

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                   "docs", "figures")
os.makedirs(OUT, exist_ok=True)


def box(ax, x, y, w, h, fc, txt="", fg="#ffffff", fs=10, weight="600", r=0.10,
        mono=False):
    ax.add_patch(FancyBboxPatch((x, y), w, h,
                                boxstyle=f"round,pad=0,rounding_size={r}",
                                facecolor=fc, edgecolor="none"))
    if txt:
        ax.text(x + w / 2, y + h / 2, txt, ha="center", va="center", color=fg,
                fontsize=fs, weight=weight, linespacing=1.45,
                family="monospace" if mono else None)


# ------------------------------------------------------------------ figure 1
def fig_fdtable(c, mode):
    """What `ls > out.txt` does to the child's file-descriptor table."""
    fig, axes = plt.subplots(1, 3, figsize=(9.8, 3.9))
    stages = [
        ("after fork()", [("0", "tty", c["panel"]), ("1", "tty", c["panel"]),
                          ("2", "tty", c["panel"])], None,
         "The child inherits a copy of the\nparent's descriptor table."),
        ("after open(\"out.txt\")", [("0", "tty", c["panel"]), ("1", "tty", c["panel"]),
                                     ("2", "tty", c["panel"]), ("3", "out.txt", c["s4"])],
         None, "open() returns the lowest free\ndescriptor — here, 3."),
        ("after dup2(3, 1)", [("0", "tty", c["panel"]), ("1", "out.txt", c["s3"]),
                              ("2", "tty", c["panel"]), ("3", "out.txt", c["s4"])],
         1, "fd 1 now points at the file.\nexecvp() keeps it: ls writes to out.txt."),
    ]
    for ax, (title, rows, hi, note) in zip(axes, stages):
        ax.set_xlim(-0.2, 5.0); ax.set_ylim(-2.4, 5.6); ax.axis("off")
        ax.text(0, 5.05, title, color=c["text"], fontsize=10.8, weight="600",
                family="monospace")
        for i, (fd, target, col) in enumerate(rows):
            y = 3.6 - i * 0.92
            fg = "#ffffff" if col is not c["panel"] else c["muted"]
            box(ax, 0, y, 0.85, 0.72, col, fd, fg=fg, fs=10.5)
            box(ax, 1.05, y, 2.9, 0.72, col, target, fg=fg, fs=10, mono=True)
            if hi is not None and i == hi:
                ax.add_patch(FancyArrowPatch((4.6, y + 0.36), (4.05, y + 0.36),
                                             arrowstyle="-|>", mutation_scale=11,
                                             color=c["s3"], lw=1.6))
        ax.text(0, -0.95, note, color=c["muted"], fontsize=9.3, va="top",
                linespacing=1.55)

    fig.suptitle("Output redirection is three system calls in the child, before exec",
                 x=0.012, ha="left", color=c["text"], fontsize=12.5, weight="600")
    fig.tight_layout(rect=[0, 0, 1, 0.92])
    save(fig, os.path.join(OUT, "fig1-fd-table"), mode)


# ------------------------------------------------------------------ figure 2
def fig_pipeline(c, mode):
    """This implementation's sequential pipeline vs. the concurrent one."""
    fig, axes = plt.subplots(2, 1, figsize=(9.6, 5.4))

    rows = [
        ("This implementation — fork, wait, fork, wait", c["s2"],
         [("fork cat", 0.0, 2.2), ("cat runs\n→ pipe", 2.2, 5.4),
          ("waitpid", 5.4, 6.2), ("fork grep", 6.2, 8.0),
          ("grep runs\n← pipe", 8.0, 11.0), ("waitpid", 11.0, 11.8)],
         "execute_command() forks and waits before returning, so execute_pipeline() "
         "starts stage n+1 only after\nstage n has exited. Correct for small inputs; "
         "it deadlocks once cat writes past the 64 KiB pipe buffer,\nbecause nothing "
         "is reading yet."),
        ("A real shell — fork every stage, then wait", c["s3"],
         [("fork cat", 0.0, 1.4), ("fork grep", 1.4, 2.8),
          ("cat and grep run concurrently, the pipe streams", 2.8, 10.4),
          ("wait all", 10.4, 11.8)],
         "Both children exist before either runs, so the pipe has a reader from the "
         "start and the writer never\nblocks indefinitely. Memory use stays bounded "
         "regardless of input size."),
    ]
    for ax, (title, col, segs, note) in zip(axes, rows):
        ax.set_xlim(-0.3, 12.3); ax.set_ylim(-2.3, 2.3); ax.axis("off")
        ax.text(-0.3, 1.75, title, color=c["text"], fontsize=11.4, weight="600")
        for label, x0, x1 in segs:
            wide = (x1 - x0) > 3.0
            fc = col if wide else c["panel"]
            fg = "#ffffff" if wide else c["muted"]
            box(ax, x0 + 0.05, 0.35, x1 - x0 - 0.1, 0.95, fc, label,
                fg=fg, fs=9.4, weight="600" if wide else "400")
        ax.annotate("", xy=(11.9, 0.05), xytext=(-0.1, 0.05),
                    arrowprops=dict(arrowstyle="-|>", color=c["faint"], lw=1.1))
        ax.text(11.9, -0.28, "time", ha="right", color=c["faint"], fontsize=9)
        ax.text(-0.3, -0.62, note, color=c["muted"], fontsize=9.3, va="top",
                linespacing=1.6)

    fig.suptitle("cat demo.txt | grep os — two ways to run a pipeline",
                 x=0.012, ha="left", color=c["text"], fontsize=12.5, weight="600")
    fig.tight_layout(rect=[0, 0, 1, 0.93])
    save(fig, os.path.join(OUT, "fig2-pipeline"), mode)


for mode, c in MODES:
    apply(c)
    fig_fdtable(c, mode)
    fig_pipeline(c, mode)
print("figures written to", OUT)
