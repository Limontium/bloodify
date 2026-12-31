# Yummysic for Linux

Yummysic retains the internal Blood namespace `bloodify`, the `app/bloodify` source path and legacy XDG and vault identifiers for upgrades. The public executable and MPRIS name are `yummysic`.

Work from the repository root on the Linux fork. The default branch is `main`. See the [release plan](docs/SPEC.md), [module map](docs/AGENT-MAP.md) and [lyrics timing notes](docs/LYRICS.md).

## Find the relevant code

- Run `source env-linux.sh` in Bash before using Blood. The script selects the local compiler and Clang wrapper.
- For changes across modules, use the local graph. Try `graphify explain visuals_linux_linux_stage_open` or `graphify explain mpris_build_metadata`.
- If the index is missing or stale, run `scripts/graphify.sh`. The module map covers installation. Without Graphify, use `blood map`, `blood show` and `rg`.
- Before changing an interface, verify callers with `blood show --callers`. Trace Blood-to-C calls by searching for the external symbol on both sides.

## Verify the change

- Run the relevant tests in [the release plan](docs/SPEC.md). Include the commands, results, cached checks and environment limits in the handoff.
- Keep code analysis local. Exclude user profiles, secrets and build outputs from the graph. Keep `graphify-out/` out of Git.
- Use synthetic data for automated playback and lyric tests. Keep credentials, account identifiers and song lyrics out of diagnostic logs.
- Distinguish a local build from a change merged into `main` or a published release.

## Keep decisions with the issue

- Read the issue and its latest comments before starting. For lyric providers, start with [the decision in #7](https://github.com/Limontium/yummysic/issues/7#issuecomment-8246663455).
- Record agreed technical decisions in the relevant GitHub issue comments in Russian. Include the rationale, source paths and symbols, related issues, verification results and remaining questions. Distinguish proposals from approved work.
- Identify local-only changes explicitly. Link to a commit or pull request once available. Keep private user data out of public comments.
