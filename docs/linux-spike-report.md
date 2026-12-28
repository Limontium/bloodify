# Bloodify Linux Port Spike — Final Report

- **Date:** 2026-12-28
- **Environment:** Ubuntu 24.04 x86-64, 2 vCPU, 4 GB RAM, clang 18, Blood `0.0.23` (`#304e45c1`, store vintage `#ce5d0f30`)
- **Base commit (`main`):** `d96a822` (untouched; nothing pushed, no PRs opened)
- **Integration branch (`linux-port-spike`):** `4eb112d` (`4eb112db70aeeccb7216b9e0a1f662d1f95b2b23`)
- **Merge order:** `D → A → B → C → E` (all clean `--no-ff` merges, zero conflicts) + integration wiring commit `4eb112d`
- **Diff vs `main`:** 31 files changed, 7,876 insertions(+), 9 deletions(−); zero macOS source files or `macos: Link` blocks modified.

## Package Status

| Pkg | Branch | Commit | Status | Summary |
| --- | --- | --- | --- | --- |
| D (`build-integration`) | `spike/build-integration` | `741800c` | Done | `soloist/linux/run.c` (`forkpty` + `/proc/<pid>/exe`), `soloist/package.blood` (`linux: Link`, `libs: []`), `env-linux.sh`, `app/bloodify/build-linux.sh`, `scripts/check-linux.sh`, `docs/linux.md`. Verified `std.os.target() is .MacOs` folds out `visuals.metal` before LLVM codegen. |
| A (`platform-net`) | `spike/platform-net` | `81ab9a8` | Done | `librespot/linux/linux.c` (all 29 `bm_*` symbols), `librespot/linux.blood` (`Web.Linux`, `Vault.Linux`, `Disk.Linux`, XDG helpers), `librespot/linux/test_linux.c`, `librespot/linux_tests.blood`, `librespot/package.blood` (`linux: Link`). HTTPS + self-contained RFC 6455 WS over libcurl 8.5.0 `CURLOPT_CONNECT_ONLY`, proxy env vars in both paths, `libsecret-1` + mode-`0600` XDG vault fallback, LRU disk cache. |
| B (`platform-audio`) | `spike/platform-audio` | `ca65958` | Done | `sound/linux/{sound_linux.h,files.c,speaker.c,tap.c,check.c,check.sh}`, `sound/linux_tests.blood`, `sound/package.blood` (`linux: Link`). WAV + pure-C native FLAC decoder, 32-tap Blackman-windowed sinc resampler to 44.1 kHz stereo `f32`, lock-free speaker ring buffer + `libpipewire-0.3` output, honest `ENOSYS` process tap for `pid > 0`. |
| C (`platform-ui`) | `spike/platform-ui` | `564d33e` | Done | `app/bloodify/linux/bloodify.c` (all `bl_*` symbols + `bl_hook`, `bl_front`, `bl_testing`, `bl_test_up`), `app/bloodify/package.blood` (`linux: Link`), XDG `state`/`cache`/`songs` dirs in `app/bloodify/main.blood`. |
| E (`visuals-desktop`) | `spike/visuals-desktop` | `3757542` | Done | `visuals/linux/{package.blood,linux.blood,linux_tests.blood}` (pure Blood, `caps: []`, CPU audio-reactive fallback mirroring `visuals.metal` API), `packaging/bloodify.desktop` (validated), `packaging/bloodify.png` (1024×1024 RGBA from `app/bloodify/pretend/icon.blood`), `packaging/README.md`. |
| Integration | `linux-port-spike` | `4eb112d` | Done | Added `"visuals/linux"` to `workspace.blood`, `Dep { name: "visuals.linux" }` to `app/bloodify/package.blood`, `screen_on_linux` in `app/bloodify/screen.blood`, `run_app_linux` + `std.os.target() is .MacOs` guards around `visuals.metal.Mtl`, `bind_external`, `clear_external`, and `librespot.{Web,Vault,Disk}.{Mac,Linux}` in `app/bloodify/main.blood` and `app/bloodify/pretend/fake.blood`. |

## Worktrees

- `/home/amirsbus1/projects/bloodify` (`linux-port-spike` @ `4eb112d`)
- `/home/amirsbus1/projects/bloodify-worktrees/build-integration` (`spike/build-integration` @ `741800c`)
- `/home/amirsbus1/projects/bloodify-worktrees/platform-net` (`spike/platform-net` @ `81ab9a8`)
- `/home/amirsbus1/projects/bloodify-worktrees/platform-audio` (`spike/platform-audio` @ `ca65958`)
- `/home/amirsbus1/projects/bloodify-worktrees/platform-ui` (`spike/platform-ui` @ `564d33e`)
- `/home/amirsbus1/projects/bloodify-worktrees/visuals-desktop` (`spike/visuals-desktop` @ `3757542`)

## Test Results (Exact Outputs)

### Blood Integrated Suite (on `linux-port-spike`)

- `blood load . && blood check vorbis visuals visuals.linux librespot sound soloist bloodify`
  - `ok: load`
  - `ok: check`
- `blood test vorbis`
  - `ok listed=0 picked=23 executed=21 passed=23 failed=0 skipped=0 refused=0 cached=2`
- `blood test visuals/visual_tests.blood visuals/ear_tests.blood visuals/flash_tests.blood`
  - `listed=0 picked=26 executed=26 passed=25 failed=1 skipped=0 refused=0`
  - Rerun timed-out test (`--timeout='visuals.a quiet piano turns, and never drops=60'`):
    `ok listed=0 picked=1 executed=1 passed=1 failed=0 skipped=0 refused=0` (26/26 pass; `visuals.metal` tests are macOS-only and trap on `objc_autoreleasePoolPush` if selected on Linux)
- `blood test visuals.linux`
  - `ok listed=0 picked=5 executed=5 passed=5 failed=0 skipped=0 refused=0`
- `blood test librespot`
  - `ok listed=0 picked=29 executed=29 passed=29 failed=0 skipped=0 refused=0` (25 existing + 4 Linux layer tests)
- `blood test soloist`
  - `ok listed=0 picked=5 executed=5 passed=5 failed=0 skipped=0 refused=0`
- `blood test sound`
  - `listed=0 picked=34 executed=34 passed=28 failed=6 skipped=0 refused=0`
  - All `speaker`, `tap`, `eq`, `tone`, and 3 `linux:` WAV/FLAC/tap tests passed.
  - The 6 failures are strictly tests that shell out to missing `ffmpeg` (`std.sys.IoError (tag 1)`):
    - `sound.every format gives ffmpeg's samples, and seeking finds the very same place`
    - `sound.mono is doubled and surround mixed down`
    - `sound.tags, cover and lyrics come out of every format`
    - `sound.damaged files give fewer answers and never a trap`
    - `sound.a folder is read in order, with its folders`
    - `sound.a length without a header is reckoned from the first frames`
- `blood test app/bloodify`
  - `ok listed=0 picked=50 executed=50 passed=50 failed=0 skipped=0 refused=0`

Note: `blood test --frozen` refuses dirty/unaccepted branch heads (`--frozen checkout differs from the accepted head`), so integrated tests ran without `--frozen`.

### Standalone C Checks

- **Package A (`librespot/linux/test_linux.c`):** compiled with `-std=c17 -O2 -Wall -Wextra -Wno-unused-parameter -Werror`, exit `0`: `os_version: Ubuntu 24.04.5 LTS`, `vault: OK` (mode `0600` file, `0700` dir, `-25300` missing), `disk: OK` (LRU eviction, atomic notes), `http+proxy: OK` (streaming GET, case-insensitive headers, 302 not followed, POST, uppercase `HTTP_PROXY` routed through loopback proxy, `NO_PROXY=127.0.0.1` bypass, `bm_http_under_way() == 0`), `ws: OK` (RFC 6455 masked TX, SHA-1+Base64 `Sec-WebSocket-Accept`, echo, fragmentation, ping/auto-pong, clean close `-2`).
- **Package B (`sound/linux/check.sh`):** zero warnings under `-Wall -Wextra`; **5,835 checks passed** under plain `-O2`, **ASan+UBSan `-O1`**, and **TSan `-O1`**. `sm_speaker_connect` returned `2` (`ENOENT`) honestly without PipeWire daemon/config.
- **Package C (`app/bloodify/linux/bloodify.c`):** zero warnings under `-Werror`; smoke test passed (`bl_alone` across `fork`/`exec`, `bl_wake` coalescing, `bl_resources`, `bl_textures == 0`, `bl_step`, `bl_details`, `bl_memory`, `bl_cpu`, `bl_give_back`, headless no-ops).
- **Package D (`soloist/linux/run.c`):** zero warnings under `-Wall -Wextra`; links `forkpty` from `libc.so.6` with `libs: []` on Ubuntu 24.04 glibc 2.39.
- **Package E (`packaging/`):** `desktop-file-validate packaging/bloodify.desktop` exited `0`; `packaging/bloodify.png` verified `1024 x 1024, 8-bit/color RGBA`.

## Build, Binary Size, Startup & RAM

- **Release bundle (`./app/bloodify/build-linux.sh`):**
  - `out/bloodify-linux/` total: **7.7 MB** (`du -sh`)
  - `out/bloodify-linux/bloodify`: **7.0 MB** stripped ELF 64-bit LSB pie executable, x86-64, dynamically linked (zero `MTL`/`objc_` symbols in `nm -D`)
  - Contains `bloodify`, `fonts/`, `NOTICES.txt` (43 KB), `bloodify.png` (137 KB), `bloodify.desktop` (257 B)
- **Fake/headless runner (`blood build --release bloodify.fake.main -o out/bloodify-fake`):** **7.1 MB**
- **Startup & XDG directories:** `out/bloodify-linux/bloodify` created `$XDG_DATA_HOME/bloodify/{Visuals,library.json,state.json}`, `$XDG_CACHE_HOME/bloodify/covers`, and `$XDG_RUNTIME_DIR/bloodify.lock`.
- **Pretend library:** `out/bloodify-fake /tmp/bl-fake-m liked 2000` loaded the pretend library in **2–4 ms** and exited `0`.
- **Screenshot status:** **None generated.** This host lacks `libwayland-dev`, `libxcb1-dev`, `libxkbcommon-dev`, `libfreetype-dev`, `libharfbuzz-dev`, `libfontconfig-dev`, `wgpu-native` v29, and Vulkan drivers/lavapipe, so `pkg/ui` built in fail-closed headless stub mode (`ui linux: built without Wayland/XCB/xkbcommon headers; native window host unavailable`). Note: `packaging/bloodify.png` (1024×1024 app icon) was rendered and verified, not a window screenshot.
- **RAM measurements** (kill criterion: `~250 MB`):
  - `out/bloodify-fake` (2s `liked` run):
    - `bl_memory()` (`/proc/self/smaps_rollup` PSS): **13–15 MB** (`13 MB` in timed run; `14–15 MB` in 2.5–4s runs)
    - `/usr/bin/time -v` MaxRSS: **23,300 kB (22.8 MB)**
  - `out/bloodify-linux/bloodify` (2s headless stub run):
    - `/usr/bin/time -v` MaxRSS: **19,440 kB (19.0 MB)**
  - Note: Real desktop RAM will be higher once Wayland/X11, `wgpu-native`/Vulkan swapchain, FreeType/HarfBuzz glyph atlas, decoded album art textures, and live PipeWire streams are loaded; it must be re-measured on a real desktop.

## Honest Unsupported / Stubbed Items

- **Window & rendering on this headless host:** `pkg/ui` compiled without Wayland/XCB/xkbcommon/FreeType/HarfBuzz/`wgpu-native`, so no real window opened and no PNG screenshot was captured. When `Runner.next` gets a failed/stub window open, it currently spins in a tight retry loop printing `ui linux: built without Wayland/XCB/xkbcommon headers; native window host unavailable`.
- **Audio codecs:** WAV and native FLAC are implemented on Linux; MP3, AAC, ALAC, and AIFF return honest `Error.NotSound`.
- **PipeWire live playback:** `sm_speaker_connect` links and invokes `libpipewire-0.3`, but this host has no PipeWire daemon or `client.conf`, so it returns `ENOENT` (`2`). Live playback, device switching, and unplug recovery were not exercised against real hardware.
- **Process audio tap (`sound/linux/tap.c`):** Out of spike scope; `pid > 0` always returns `open = false`, `error = ENOSYS` (`38`). `pid == 0` provides an in-memory ring buffer so `sound/tap/tap_tests.blood` passes.
- **Visualizer (`visuals.linux`):** Pure-Blood CPU audio-reactive fallback rendering BGRA8 into `s.out` (does not execute arbitrary WGSL fragment shaders; `target` external GPU texture is ignored; `screen_on_linux` leaves `Frame.texture = 0` so `window_loop` does not yet upload CPU BGRA8 pixels to `ui.Window`).
- **Media keys / Now Playing (MPRIS2):** `bl_now` and `bl_art` store metadata safely in memory; no D-Bus MPRIS2 service is registered yet (`libdbus-1-dev` is absent, though `gio-2.0`/GDBus dev headers are installed).
- **Window/desktop helpers in `app/bloodify/linux/bloodify.c`:** `bl_textures` returns `0`; `bl_before`, `bl_follow`, `bl_live`, `bl_size`, `bl_lights`, `bl_drag`, `bl_fullscreen`, `bl_hide_pointer`, `bl_still`, `bl_busy`, `bl_playing`, and `bl_line` are honest no-ops. `bl_copy`/`bl_key_copied`/`bl_folder`/`bl_browse`/`bl_reveal` are implemented via safe fork/exec (`wl-copy`/`xclip`/`xsel`, `zenity`/`kdialog`, `xdg-open`) and no-op when headless.
- **Soloist:** `soloist/linux/run.c` compiles and passes `soloist` tests, but `soloist/install.blood` still targets the macOS arm64 tarball and `codesign`.
- **Out-of-scope items:** Soloist live playback, lyrics overlay outside the window, menu-bar/tray extras, AppImage/AUR packaging, real Spotify login test.

## Risks & Open Issues

1. **`window_loop` tight spin when `ui.Window` fails to open:** Observed 234k–612k turns in 2–4 s (100% of one core, ~20 MB/s stderr) when `pkg/ui` runs without desktop headers. Fix: detect failed window open after initial setup and exit cleanly with a non-zero error instead of retrying forever.
2. **Hardcoded Debian/Ubuntu multiarch `-I` paths:** `librespot/package.blood` and `sound/package.blood` pass `-I/usr/include/x86_64-linux-gnu/...` in `c_flags` because Blood 0.0.23 has no `pkg-config` field in `Link` and rejects absolute `include_dirs`. Non-x86-64 Linux or other distros will need matching flags.
3. **SOCKS5 & `wss://` proxy live testing:** Proxy env vars (`HTTPS_PROXY`, `HTTP_PROXY`, `ALL_PROXY`, `NO_PROXY`, upper/lower) are wired into both libcurl HTTP and WS paths; HTTP proxy + `NO_PROXY` were verified on loopback, while SOCKS5 and `wss://` over HTTPS/CONNECT proxy were not tested against live proxies.
4. **glibc < 2.34 compatibility:** `soloist/package.blood` uses `libs: []` (Ubuntu 24.04 glibc 2.39 links `forkpty` from `libc.so.6`); older glibc requires `"util"`.
5. **macOS-phrased error strings & callers:** `librespot/spot.blood` and `librespot/fake.blood` still reference `Web.Mac`/`Vault.Mac`/`Disk.Mac` (which work on Linux via `bm_*`), and `librespot/error.blood` still uses macOS wording (`"This Mac"`, `"The Keychain"`).
6. **FLAC CRC-16 footer & seek scaling:** `sound/linux/files.c` skips CRC-16 footer validation; non-subset FLACs lacking a `SEEKTABLE` linearly decode frames on seek.

## Exact Next Steps for Real Desktop & Spotify Playback

1. **Install desktop UI & audio deps** (see `docs/linux.md` for exact `apt`/`pacman` names): `libwayland-dev`, `libxkbcommon-dev`, `libxcb1-dev`, `libxcb-randr0-dev`, `libfreetype-dev`, `libharfbuzz-dev`, `libfontconfig-dev`, `libdbus-1-dev`, `mesa-vulkan-drivers` (or GPU ICD), `wgpu-native` v29 in `/usr/local/{include/webgpu,lib}`, `ffmpeg` (for `sound/files` tests), plus runtime `pipewire`, `gnome-keyring`/`kwallet`/Secret Service, `xdg-utils`, `wl-clipboard`/`xclip`, and `zenity`/`kdialog`.
2. **Rebuild & capture real screenshot:** run `./app/bloodify/build-linux.sh`, run `out/bloodify-fake` (or `bloodify.shots.main` on Linux) on a Wayland/X11 session (or under Weston headless + lavapipe), inspect rendered typography/colors/layout, and re-measure PSS/MaxRSS.
3. **Fix `window_loop` stub spin:** bail out cleanly if `ui.app.Runner` fails to open a window after the first attempt.
4. **Wire `visuals.linux` pixels into the stage view:** call `Stage.pixels(mut out)` and upload the BGRA8 buffer to `ui.Window` (or add a wgpu-native WGSL visualizer backend consuming `Visual.wgsl()`).
5. **Verify real PipeWire playback:** run a local WAV and FLAC through `sound.Speaker.open` against a running PipeWire daemon, test output switching and unplug/reconnect, and add MP3/AAC/ALAC decoding if needed for local libraries.
6. **Test real Spotify sign-in & playback:** run `spot check`, `spot login` (verifying `xdg-open` + `libsecret-1` or mode-`0600` vault persistence), play a track end-to-end through `vorbis` + PipeWire, and test behind both `http://` and `socks5h://` proxies.
7. **Desktop integration polish:** add a GDBus MPRIS2 bridge consuming `bl_now`/`bl_art` (using the already-installed `gio-2.0` headers), wire logind sleep inhibition to `bl_busy`, and evaluate `xdg-desktop-portal` FileChooser + reduce-motion settings.
8. **CI:** run `scripts/check-linux.sh` in a container with the `apt` desktop deps + lavapipe + `ffmpeg`.
