#!/usr/bin/env bash
# Build the local code graph without a semantic backend.
set -euo pipefail
cd "$(dirname "$0")/.."
source env-linux.sh
graphify extract . --code-only
graphify cluster-only . --no-label
blood --json map --deps --limit 10000 > graphify-out/blood-deps.json
blood --json show --callers visuals.linux.Stage.open > graphify-out/stage-callers.json
python3 - <<'PY'
import json
from pathlib import Path

out = Path("graphify-out")
graph = json.loads((out / "graph.json").read_text())
files = {n.get("source_file", "") for n in graph["nodes"]}
for suffix in (".blood", ".c"):
    print(suffix, sum(f.endswith(suffix) for f in files), "files in graph")
stage = "visuals_linux_linux_stage_open"
calls = [e for e in graph["links"] if e["target"] == stage and e["relation"] == "calls"]
count = json.loads((out / "stage-callers.json").read_text())["count"]
print(f"Stage.open incoming calls: Graphify {len(calls)}, Blood {count}")
print(out / "graph.html")
PY
