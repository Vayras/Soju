# soju

A light, pack-based rompler plugin (AU / VST3 / standalone) built with JUCE.

- **Light:** only the patch you choose is decoded into memory. Samples ship as FLAC.
- **Pack-specific UI:** each pack brings its own accent colour and background. The panel stays minimal: pack, patch and six knobs.
- **Six knobs:** Tone, Attack, Release (Shape) and Motion, Echo, Space (Colour). Echo is a dotted-eighth delay synced to the host tempo.

## Packs

soju looks for packs in `~/Music/soju/Packs/`. A pack is a folder:

```
Matrix 12/
  pack.json        name, accent, credit, background, patches[]
  samples/...      FLAC (or WAV) files
  skin/bg.png      1624x540 background (2x of the 812x270 panel)
```

`pack.json` patch entry:

```json
{ "name": "Deep Space III", "category": "Pads", "gain": 0.8, "velocity": 0.45,
  "defaults": { "tone": 100, "attack": 0, "release": 64, "motion": 22, "echo": 0, "space": 34 },
  "zones": [ { "file": "samples/Deep Space III/036_000_00.flac", "root": 36, "lo": 6, "hi": 40,
               "vlo": 0, "vhi": 127, "tune": 0.0, "gain": 1.24, "start": 0,
               "loop": [97081, 167525], "xfade": 5292 } ] }
```

Loop points are frames in the file, and the end is inclusive. `xfade` is an equal-power crossfade, in frames, baked in at load time.

Pack builders live in `tools/` (`tools/packs/*.py`). They download nothing themselves; point them at the source sample folders.

## Build

macOS builds run on GitHub Actions (`.github/workflows/build.yml`) and produce universal AU, VST3 and standalone zips as artifacts.

Local build:

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target soju_VST3 soju_Standalone
```

`-DSOJU_TESTS=ON` adds `soju_render`, an offline renderer used to check pitch, levels and clicks for each pack.
