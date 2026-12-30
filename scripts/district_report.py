"""Validate and summarize two unedited LUCID city route logs and GPU samples."""
import csv
from pathlib import Path
import re
import sys

NAMES = ["East Market", "North Heights", "Foundry East", "Southbank", "West End", "Alder Court", "Exchange Square", "Freight Yard", "Willow Green", "Lantern Quay", "Lantern Arcade"]


def collect(folder, mode):
    entries = []
    log = (folder / f"{mode}.log").read_text(errors="replace")
    for line in log.splitlines():
        if "LUCID BASELINE " in line:
            entries.append(dict(re.findall(r"(\w+)=([\w.]+)", line.split("LUCID BASELINE ")[1])))
    expected = [(str(k), view) for k in range(len(NAMES)) for view in ("walk", "air")]
    if [(r["zone"], r["mode"]) for r in entries] != expected:
        raise ValueError(f"{mode} missing, duplicated or unordered measurements")
    for r in entries:
        distance = 27 if r["mode"] == "walk" else 134.25
        if (r["size"] != "1920x1080" or int(r["frames"]) != 180 or
                abs(float(r["travel"])-distance) > .05 or
                (mode == "fixed" and float(r["scale"]) != 100)):
            raise ValueError(f"Unexpected {mode} route or display configuration {r}")
    with (folder / f"{mode}.csv").open() as f:
        gpu = [list(map(float, row)) for row in csv.reader(f) if row]
    if len(gpu)<10:
        raise ValueError("Missing GPU telemetry")
    return entries, gpu


def report(folder):
    lines = ["# District and courtyard benchmark", "", "After 360 startup ticks, each result covers 180 measured frames at 1920 × 1080 after a 90-tick settle. Slow frames exceed 1/30 second. Scale is sampled at the end of each leg. RSS is the Unreal process resident memory at that point. GPU memory includes other applications.", ""]
    failures = []
    for mode in ("fixed", "adaptive"):
        rows, gpu = collect(folder, mode)
        peak = max(v[0] for v in gpu)
        if peak > 3276.8:
            failures.append(f"{mode} memory budget")
        lines.extend([f"## {mode.title()}", "",
                      f"GPU memory started at {gpu[0][0]:.0f} MiB and peaked at {peak:.0f} MiB. Peak temperature was {max(v[1] for v in gpu):.1f} °C.", "",
                      "| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |",
                      "| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |"])
        for r in rows:
            name = NAMES[int(r["zone"])]
            keys = ("mode", "scale", "fps", "p95", "max", "slow", "rssMiB")
            lines.append("| " + " | ".join([name]+[r[k] for k in keys]) + " |")
            if int(r["slow"]) or float(r["fps"]) < 30:
                failures.append(f"{mode} {name} {r['mode']}")
        lines.append("")
    if failures:
        lines.append("Guardrail misses include " + ", ".join(failures) + ".")
    (folder / "measurements.md").write_text("\n".join(lines)+"\n")
    if failures:
        raise SystemExit("Review performance misses in measurements.md")


if __name__ == "__main__":
    report(Path(sys.argv[1]))
