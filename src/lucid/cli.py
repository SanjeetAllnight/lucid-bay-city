"""Command-line demo runner."""
from __future__ import annotations

import argparse
from pathlib import Path

import numpy as np

from lucid.hydro import HydroConfig, simulate_flood
from lucid.terrain import make_demo_terrain


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Run the LUCID synthetic flood demo")
    parser.add_argument("--nx", type=int, default=128)
    parser.add_argument("--ny", type=int, default=128)
    parser.add_argument("--cell-size", type=float, default=5.0, help="square cell size in metres")
    parser.add_argument("--duration", type=float, default=900.0, help="simulation duration in seconds")
    parser.add_argument("--rain-mm-hour", type=float, default=60.0)
    parser.add_argument("--output", type=Path, default=Path("outputs"))
    parser.add_argument("--no-plot", action="store_true", help="skip optional PNG rendering")
    parser.add_argument("--compare", action="store_true", help="also simulate removal of the road")
    return parser


def main() -> None:
    args = build_parser().parse_args()
    if args.rain_mm_hour < 0:
        raise SystemExit("--rain-mm-hour must be non-negative")

    _, _, terrain = make_demo_terrain(args.nx, args.ny, args.cell_size, args.cell_size)
    rainfall_m_s = (args.rain_mm_hour / 1000.0) / 3600.0
    config = HydroConfig(
        dx=args.cell_size,
        dy=args.cell_size,
        duration_s=args.duration,
        rainfall_m_s=rainfall_m_s,
    )

    from lucid.report import save_run, compare

    interval = max(args.duration / 30, 1)
    result = simulate_flood(terrain, config, save_interval_s=interval)
    save_run(args.output, config, terrain, result, True, interval, not args.no_plot)
    if args.compare:
        _, _, natural = make_demo_terrain(args.nx, args.ny, config.dx, config.dy, road=False)
        branch = simulate_flood(natural, config, save_interval_s=interval)
        save_run(args.output / "without-road", config, natural, branch, False,
                 interval, not args.no_plot)
        if not args.no_plot:
            # The sculpted model represents one specific storm and landscape.
            # Keep a flat map available for arbitrary grids and rain.
            if (args.nx, args.ny, args.cell_size, args.duration, args.rain_mm_hour) == (
                128, 128, 5, 900, 60
            ):
                from lucid.exhibit import build

                build(args.output, args.output / "compare.html")
            else:
                compare(args.output, config, (terrain, natural), (result, branch))


if __name__ == "__main__":
    main()
