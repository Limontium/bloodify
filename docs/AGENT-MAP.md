# Yummysic module map

The dependency table records the audit of `main` at `3355505`. For current changes, inspect the working tree. See the [release plan and acceptance criteria](SPEC.md).

Run these commands in Bash from the repository root.

```bash
source env-linux.sh
blood --version
blood map app/bloodify
blood show --callers visuals.linux.Stage.open
blood --json map --deps --limit 10000
```

Blood 0.0.23 was used for the audit. The default output limit hides some dependencies. Confirm callers with the compiler and search for events, D-Bus strings and C bindings with ripgrep. For example, run `rg -n 'Stage.open|Gpu.open|vl_open' visuals/linux app/bloodify/canvas.blood`.

## Where to start

| Task | Entry points | Verification |
|---|---|---|
| Shutdown and restore | main.blood, seam.blood and workers.blood in app/bloodify | P0.0 with a temporary profile |
| Visuals | Canvas.open → Stage.open → visuals/linux/gpu.c | Seven direct callers of Stage.open, five in linux_tests.blood |
| Media keys and cover art | app/bloodify/linux/bloodify.c, mpris_build_metadata | Check D-Bus metadata across track changes and missing artwork |
| Event handling | app/bloodify/on.blood, State.happen | The audit reported max_cc=259. Cover state transitions before extracting handlers |
| Soloist | app/bloodify/draw/solo.blood, app/bloodify/solo.blood, soloist | bash soloist/fake/test.sh |
| Album Art and lyrics | draw/stage.blood, draw/right.blood, workers.blood, spotify.blood in app/bloodify | [Timing tests and manual checks](LYRICS.md) |

## Graphify for Codex

On a new machine with uv, run `uv tool install 'graphifyy[blood]==0.9.138'`. The tested parser is tree-sitter-blood 0.1.4. The base install missed all seven Stage.open callers. When adding the Blood extra, move any existing graphify-out directory outside the project before rebuilding to avoid stale cache entries.

After changing source files, run the following from the repository root.

```bash
scripts/graphify.sh
graphify explain visuals_linux_linux_stage_open
graphify explain mpris_build_metadata
```

The script indexes working tree code, including new files, subject to ignore rules. Extraction and clustering run locally without an LLM. Open the interactive map with `xdg-open graphify-out/graph.html`. The directory also contains GRAPH_REPORT.md, graph.json, blood-deps.json and stage-callers.json.

With the parser enabled, the graph matched all seven callers at 3355505. It resolved Stage.open → Gpu.open. Verify the binding to vl_open in C manually. The parser extracted only part of sound/linux/minimp3.h. Use node IDs from graph.json to disambiguate method names.

[GitNexus](https://github.com/abhigyanpatwari/GitNexus#supported-languages) lists C support. Blood was absent at the time of the audit. For C, clangd is available locally. Generate compile_commands.json with the actual compiler flags when needed.

## Blood module dependencies

Each row lists the source module and its dependencies with static counts from blood map. These counts include tests, exclude external packages and do not measure runtime cost.

| Module | Depends on |
|---|---|
| `app` | `librespot` (30), `sound/speaker` (9), `sound/eq` (8), `vorbis` (7), `sound` (5) |
| `app/bloodify` | `app/bloodify/model` (254), `librespot` (232), `soloist` (49), `sound/speaker` (32), `visuals/linux` (22), `app/bloodify/draw` (21), `visuals` (21), `sound/files` (16), `sound/tap` (16), `sound` (15), `sound/eq` (15), `vorbis` (10), `app/bloodify/pretend` (3) |
| `app/bloodify/draw` | `app/bloodify` (360), `app/bloodify/model` (66), `sound/eq` (3) |
| `app/bloodify/model` | `app/bloodify` (4) |
| `app/bloodify/pretend` | `app/bloodify` (49), `app/bloodify/model` (31), `app/bloodify/draw` (8), `librespot` (8), `soloist` (2), `sound/eq` (2), `sound` (1), `visuals` (1), `visuals/linux` (1) |
| `app/panel` | `app/bloodify` (45), `app/wire` (21), `visuals` (17), `app/bloodify/draw` (15), `app/bloodify/model` (7) |
| `app/wire` | `app/bloodify/model` (37), `app/bloodify` (18) |
| `soloist` | `librespot` (52) |
| `sound` | `sound/files` (1), `sound/speaker` (1), `sound/tap` (1) |
| `sound/files` | `sound` (8) |
| `sound/speaker` | `sound` (16) |
| `sound/tap` | `sound` (14), `sound/speaker` (13), `sound/eq` (3) |
| `sound/tone` | `sound/files` (24), `sound/eq` (18), `sound/speaker` (9), `sound` (8) |
| `visuals/linux` | `visuals` (11) |
| `visuals/page` | `visuals` (26) |
| `visuals/vis` | `visuals` (42), `visuals/linux` (17) |
| `vorbis/check` | `vorbis` (25) |
