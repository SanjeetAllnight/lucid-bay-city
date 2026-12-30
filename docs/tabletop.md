# LUCID — The Other Side

**Open [index.html](../index.html) in a browser.** The entire exhibit travels in that one file, including both storms, the terrain, and the fonts. It works offline.

![A tabletop landscape at the end of the storm with water pooling against the raised road](lucid.png)

## Try the experiment

Select **Remove road** at 15:00. The uphill pin drops from 72 mm to 15 mm, while the downhill pin rises from 4 mm to 15 mm. Both landscapes still hold 6,144 m³ of water.

- **Replay** plays 15 simulated minutes in about 20 seconds. Pause or drag the scrubber to any 30-second observation. Home and End jump to the first and last frames when the scrubber has focus.
- **Remove road** and **Restore road** switch histories at the same instant. The road was either present or absent from the start.
- Select exposed ground or water to see both readings at one grid cell. Select it again or press Escape to dismiss. With the terrain focused, press Enter to inspect the centre and use the arrow keys to move. Hold Shift to move five cells.
- **About this model** explains assumptions. The full-screen control is available where the browser supports it.

## What the colours mean

The two runs use a synthetic 640 m square, 128 × 128 cells, dry initial conditions and uniform rain at 60 mm/h. The first-order shallow-water solver uses reflective walls. Water pools at the boundaries. The calculation excludes infiltration, drains and buildings. This educational example cannot forecast real flooding.

Measurements use the simulated data. The two fixed pins correspond to grid coordinates (row 84, column 76) and (row 84, column 85), counting north and east from zero. The area counts cells that reach at least 30 mm at the displayed instant. This is a visual comparison threshold with no safety meaning.

The fixed orthographic model exaggerates relief and road width. Trees and rocks provide scale and do not affect water movement. The browser projects the water field onto the terrain and interpolates between cell centres for colour. The inspector reports individual cell depths. See the [numerical notes](numerical_methods/wetting-drying-and-well-balanced-scheme.md) for the solver details.

## Rebuild from source

These commands are for development on Linux with uv. Viewing the exhibit requires only the HTML file.

```bash
./setup.sh
.venv/bin/lucid-demo --compare
.venv/bin/python scripts/build_exhibit.py
```

The first command installs the Python dependencies in .venv and runs the tests. The second recreates both simulations in outputs/ and builds outputs/compare.html. The last command repacks the saved observations into index.html. When editing the exhibit alone, only the last command is needed.

Use a separate output directory for other rainfall rates, grid sizes or durations. Custom runs retain the original flat comparison viewer because the relief and labels are specific to this site and storm.

```bash
.venv/bin/lucid-demo --compare --rain-mm-hour 30 --output outputs/lighter-rain
```

Each run writes an NPZ file, a JSON manifest with water accounting and hashes, and a depth plot. The alternate run is under without-road/. The --no-plot option skips both plots and the viewer.

## Artwork and verification

- [Exhibit sources](../src/lucid/exhibit/) include the browser code, baked artwork, and locally bundled Inter and IBM Plex Mono fonts with their SIL Open Font Licenses.
- [The model renderer](../scripts/relief/) generates the relief, scenery, shadows, and projection maps. To regenerate these assets after the default simulations, run `.venv/bin/python scripts/relief/render.py` and then repack the HTML. This optional operation needs g++ with OpenMP, GLM headers and Pillow with WebP support. The included artwork is ready for use.
- [Browser tests](../tests/browser/exhibit.cjs) run offline in Chromium after dependency installation. They exercise touch, keyboard, full-screen, comparison timing, playback and automated accessibility checks.

```bash
npm ci --prefix tests/browser --ignore-scripts
CHROME_BIN=/opt/google/chrome/chrome npm --prefix tests/browser test
```
