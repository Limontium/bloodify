# Yummysic for Omarchy — first Linux release

Baseline audit on 30 December 2026 at `3355505`. The Linux fork uses `main`. See the [module map](AGENT-MAP.md), [lyrics timing notes](LYRICS.md) and [GitHub issues](https://github.com/Limontium/yummysic/issues).

## Goal

An Omarchy x86_64 user can install one package, start the player from the launcher, play local music, sign in to Spotify when eligible and control playback from Hyprland. The user should not need to install a compiler or WebGPU library manually.

## Release 0.2.5

See the [changelog](../CHANGELOG.md) for installation and the [Linux guide](../app/bloodify/linux/README.md) for packaging. Both formats use the same release executable. Check the BUILD file against the tag and verify SHA256SUMS.

Start follow-up work from v0.2.5. Priorities are clean-machine upgrade testing (#4), live GPU measurements (#17), tray behaviour (#16) and MPRIS artwork (#12). Preserve the old XDG and credential identifiers until migration is tested. The internal Blood namespace and source path remain bloodify and app/bloodify.

Run the following in Bash from the repository root.

```bash
source env-linux.sh
blood test app/bloodify app/wire sound librespot soloist vorbis --timeout 300
blood check app/panel
blood test visuals --timeout 300
bash soloist/fake/test.sh
```

Use a temporary profile for manual checks. Compare lyrics in both views, with Auto on and off, after restarting, and while scrolling. Check playback and media keys on a Wayland desktop with a hardware driver.

## Work and ownership

### P0.0 — Persistence on exit

In app/bloodify, main.blood calls State.ended before closing chores. In seam.blood the app removes place.json before confirming the state.json write. In workers.blood background writes discard errors. A delayed older snapshot or a failed write could lose recent changes. Data loss has not been reproduced.

Use a temporary profile with local tracks. Delay a background write, replace the queue with one of equal length, seek, change volume, close the window, release the write and restart. Separately simulate a failed state.json write. Test windowed and headless exits. A successful exit must preserve the latest queue and position. On failure retain a readable snapshot and report the error without exposing the profile. Avoid waiting on network requests during shutdown.

### P0.1 — Graphics and QA

Test both local builds on Intel UHD 630 and GTX 1650 Mobile. Record Vulkan adapter, driver, scale and launch method. Check cold start, 100% and 150% scaling, resizing, Album Art and return to the library. Compare CPU and memory over five minutes each at idle, during playback and with visuals.

The native player no longer starts the shader worker. For standalone shader tests, trace NoStage through Stage.open and NoStage.why in visuals/linux/linux.blood and vl_open in visuals/linux/gpu.c. Distinguish missing adapters, device failures and shader errors. Keep audio playing if only the visualizer fails. Require 9/9 on supported hardware and a failure test with useful diagnostics.

### P0.2 — Packaging and release

Work in .github/workflows/linux.yml and packaging/arch. CI uses scripts/package-linux.sh for the archive. The Arch package currently requires a local makepkg run. Compare CI output with the local bundle and test without a system copy of wgpu-native.

Build Arch packages in a clean environment. Pin Blood, Clang/LLD and wgpu-native 29.0.1.1. Verify download hashes and bundled licenses. Track the recipe in Git without machine-specific paths. Obtain approval before publication.

Build both artifacts from one SHA and include SHA256SUMS. On clean Omarchy without /usr/local/lib/libwgpu_native.so, check both builds for font and library resolution, launcher and terminal startup, upgrades and removal preserving user data. Repeat on another CPU in the second phase.

### P0.3 — Sign-in and playback

Inspect librespot/linux/linux.c, soloist/linux and sound/linux. Begin with local MP3, FLAC and WAV files in a clean profile. Test browser sign-in with an authorized Premium test account, restart, sign-out and sign-in. Cover network loss, account restrictions, unavailable Soloist, PipeWire output changes and resume from sleep. Use simulated services for automation.

When Secret Service is unavailable, the baseline allows a file with mode 0600. Provide an explicit storage choice and session-only mode. Verify migration to the keyring and clearing both stores on sign-out. Local music must work offline without sign-in. Explain network errors, retain the queue and exclude keys and tokens from logs. Identify which modes were verified on a real account.

### P1 — Desktop and library

- Desktop integration. Add mpris:artUrl from the cover cache in mpris_build_metadata in app/bloodify/linux/bloodify.c. Clear stale artwork. Check playerctl, pause, seek, media keys, missing artwork, tray availability, repeated launch and Quit.
- Interface. Design a compact Hyprland layout in app/bloodify/draw and settings. At 480 logical pixels, long Cyrillic titles must leave buttons accessible. Verify keyboard navigation and mode restoration.
- Audio. After P0.3, evaluate AAC, ALAC and AIFF via system decoders. Test import, duration, seeking, damaged files and missing decoders. Measure package size before choosing dependencies.
- Omarchy. Test the installed panel and Hyprland bindings. Offer an optional system palette with readable selection in light and dark themes and a fallback for missing files. Leave global desktop settings unchanged.
- Performance. Use P0.1 measurements to select one expensive operation. Compare three runs before and after with the same track, window and GPU. Report median CPU, RSS and dropped frames. Reject changes that introduce audio glitches.

### P2 — After the stable release

Evaluate Spotify Connect in an isolated prototype after checking source availability. The baseline had no origin/connect reference. Verify playback transfer between phone and PC, queue synchronization and network recovery before deciding whether to merge.

## Agent handoff

The coordinator records the base SHA and assigns a branch and worktree per task. P0.1–P0.3 can run in parallel. Assign one owner to shared files. Reproduce the issue, add a focused test and make the smallest effective fix. Report SHA, changed files, commands, results, environment limits and rollback steps. Omit secrets and personal data. After integration, rerun all three suites and check both artifacts. Resolve launch, data integrity and playback blockers before release.
