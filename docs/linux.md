# Bloodify on Linux (Port Spike)

This document records the verified Blood 0.0.23 platform-conditional rules, Linux dependencies, build/check steps, and known limits from the Linux port spike.

## Arch Linux Quickstart

Verified package names (official repos unless noted); run top to bottom on a fresh Arch install:

```bash
# 1. System dependencies (headers included: Arch does not split -dev packages)
sudo pacman -S --needed git unzip clang pkgconf curl pipewire libsecret glib2 \
  wayland libxkbcommon libxcb freetype2 harfbuzz fontconfig dbus \
  vulkan-icd-loader vulkan-headers mesa ffmpeg xdg-utils zenity wl-clipboard xclip

# 2. wgpu-native v29 (not in the official repos; AUR has wgpu-native 29.0.1.1,
#    or install the upstream release where pkg/ui looks for it):
curl -L -o /tmp/wgpu-native.zip \
  https://github.com/gfx-rs/wgpu-native/releases/download/v29.0.1.1/wgpu-linux-x86_64-release.zip
sudo unzip -o /tmp/wgpu-native.zip -d /usr/local
sudo ldconfig
ls /usr/local/include/webgpu/webgpu.h /usr/local/lib/libwgpu_native.so

# 3. Blood, pinned to the version this workspace requires (0.0.23; newer
#    releases rename APIs this code still uses):
curl -fsSL https://github.com/anomalyco/blood/raw/HEAD/tools/install/install.sh -o /tmp/blood-install.sh
sh /tmp/blood-install.sh --version 0.0.23
export PATH="$HOME/.blood/bin:$PATH"
blood --version

# 4. Clone, fetch locked packages, test, build, run:
git clone -b linux-port-spike https://github.com/Artyomza312/Linux-bloodify.git
cd Linux-bloodify
blood load .
blood pkg fetch
scripts/check-linux.sh
./out/bloodify-linux/bloodify
```

Notes:

- `mesa` provides the Vulkan ICD for Intel/AMD; NVIDIA users should install
  their vendor driver instead. Without a working Vulkan driver the window
  will not open and the app now exits with an error after 15 seconds instead
  of spinning.
- Header search paths in `package.blood` files cover both Debian multiarch
  (`/usr/lib/x86_64-linux-gnu/...`) and Arch/Fedora (`/usr/lib/...`) layouts;
  clang silently ignores `-I` directories that do not exist.
- Clang 23 (Arch) disables GNU inline assembly by default, which
  `pkg/ui`'s Linux shell needs; `scripts/check-linux.sh` and
  `app/bloodify/build-linux.sh` handle this via `env-linux.sh`, which
  points `BLOOD_CC` at `scripts/clang-linux.sh` (adds
  `-fgnu-inline-asm`). For manual `blood` commands, `source
  env-linux.sh` first. Blood does not forward `CFLAGS` to clang.
- Behind a proxy, export `HTTPS_PROXY` (http or socks5) before `blood pkg
  fetch` and before running the app; libcurl honors it.

## Blood 0.0.23 Platform Conditionals

Verified against `blood 0.0.23 (#304e45c1)`, `blood guide ffi`, `~/.blood/toolchains/v0.0.23/share/skill/references/language.md`, and local build probes on Ubuntu 24.04 x86-64:

### Per-OS native linking (`Ffi`)

`package.blood` manifests declare platform-specific C builds and link flags via `Ffi.{common,macos,linux,windows}` `Link` blocks:

- Supported `Link` fields: `c_sources`, `include_dirs`, `c_flags`, `libs`, `lib_dirs`, `frameworks`, `ld_flags`.
- Native `ld_flags` allow only:
  - `-pthread`
  - `-Wl,-rpath,<dir>`
  - `-L<dir>` (no space after `-L`; path inside the package such as `vendor/lib`, or under `/usr/lib`, `/usr/local/lib`, or `/opt/homebrew/lib`)
  - `-Wl,/SUBSYSTEM:WINDOWS` (Windows only)
- On macOS, `-Wl,-rpath,@loader_path/lib` finds shared libraries beside the binary. **Linux `$ORIGIN` is refused** by Blood 0.0.23.

### Optional ELF dependencies (`optional=<lib>`)

On Linux, `pkg/ui` (see `~/.cache/blood/v1/pkgs/2d8c5fc9a8c72a319e504cd822a4dd6c45770d2f3694f727d7c91d4114fbfb63/package.blood` and `linux/ui_linux.h`) avoids hard-requiring desktop `-dev` libraries on headless builds by combining:

1. `__has_include(...)` checks in C (`linux/ui_linux.h`).
2. `UI_LINUX_DEP_LIB("name")`, which emits an ELF `SHT_LLVM_DEPENDENT_LIBRARIES` (`0x6fff4c04`) entry in `.deplibs` only when the matching header exists.
3. `optional=<lib>` entries in `linux: Link { libs: [...] }`, which allowlist `.deplibs` records without forcing `-l<lib>` on headless builds.

When those headers are absent, `pkg/ui` compiles fail-closed stubs returning `NULL` / `0` / `false` with `errno = ENOSYS`.

### Target pruning (`std.os.target()`)

Use typed `std.os.target() is .Linux` (or `.MacOs`, `.Windows`, `.Wasm`) / `match std.os.target()` rather than raw numeric tags. Testing `std.os.target()` directly allows `prune_target_blocks` to fold dead branches before LLVM codegen.

### `visuals.metal` behavior on Linux (verified)

Empirically tested on Ubuntu 24.04 x86-64 with Blood 0.0.23 (both single-package and separate `metal` dependency mirroring `visuals.metal` with `macos: Link { frameworks: ["Foundation", "Metal"] }`, plus inspecting `--emit ir` shards):

- **Package check:** `blood check visuals.metal` passes (`ok: check`) on Linux.
- **Guarded calls (`if std.os.target() is .MacOs { ... }`):** `prune_target_blocks` folds the entire branch out before codegen. The emitted IR contains **zero** references to `MTL*`, `objc_*`, `NSString`, or `newCommandQueue`. `blood build` links cleanly (only `libc.so.6` in `ldd`) and exits `0`.
- **Unguarded calls:**
  - Blood 0.0.23 lowers `objc_autoreleasePoolPush`, `objc_autoreleasePoolPop`, and `objc_msgSend` to `internal` trap stubs (`call void @llvm.trap(); unreachable`) on Linux, and lowers `@objc_class(...)` to an `internal global ptr null`. If executed, they crash at runtime with `SIGILL` (`ud2`).
  - Non-ObjC C symbols such as `MTLCreateSystemDefaultDevice` are emitted as real external declarations (`declare ptr @MTLCreateSystemDefaultDevice()`). If **reachable** on Linux (not folded by `prune_target_blocks` and not dead-code-eliminated behind an earlier `objc_*` trap stub), **`blood build` fails at link time** with:
    ```
    undefined reference to `MTLCreateSystemDefaultDevice'
    ```
- **Takeaway for `app/bloodify`:** Keeping `Dep { name: "visuals.metal", allow_ffi: true }` in `app/bloodify/package.blood` does **not** break Linux linking as long as every call/provide touching `visuals.metal.Mtl` is guarded by `if std.os.target() is .MacOs { ... }`.

## Build Dependencies

### Required (headless / core)

| Purpose | Ubuntu / Debian (`apt`) | Arch Linux (`pacman`) |
|---|---|---|
| C compiler & toolchain | `clang pkg-config` | `clang pkgconf` |
| HTTP / TLS (`libcurl`) | `libcurl4-openssl-dev` | `curl` |
| Audio (`libpipewire-0.3`, `libspa-0.2`) | `libpipewire-0.3-dev` | `pipewire` |
| Secret storage (`libsecret-1`) | `libsecret-1-dev` | `libsecret` |
| GLib / GIO / GObject | `libglib2.0-dev` | `glib2` |

```bash
# Ubuntu / Debian
sudo apt install clang pkg-config libcurl4-openssl-dev libpipewire-0.3-dev libsecret-1-dev libglib2.0-dev

# Arch Linux
sudo pacman -S clang pkgconf curl pipewire libsecret glib2
```

### Desktop UI (full window + text shaping + Vulkan)

Derived from `pkg/ui`'s `package.blood` and `linux/ui_linux.h` `__has_include` checks:

| Feature (`ui_linux.h` guard) | Ubuntu / Debian (`apt`) | Arch Linux (`pacman`) |
|---|---|---|
| Wayland / X11 / XKB (`UI_LINUX_HAS_SHELL`) | `libwayland-dev libxkbcommon-dev libxcb1-dev libxcb-randr0-dev` | `wayland libxkbcommon libxcb` |
| Text shaping & fonts (`UI_LINUX_HAS_TEXT`) | `libfreetype-dev libharfbuzz-dev libfontconfig-dev` | `freetype2 harfbuzz fontconfig` |
| Accessibility / AT-SPI (`UI_LINUX_HAS_ATSPI`) | `libdbus-1-dev` | `dbus` |
| Vulkan driver / ICD | `mesa-vulkan-drivers` (or GPU vendor ICD) | `vulkan-icd-loader mesa` (or GPU vendor ICD) |
| WebGPU (`UI_LINUX_HAS_WGPU`) | `wgpu-native` v29 (manual install below) | `wgpu-native` v29 (manual install below) |

```bash
# Ubuntu / Debian
sudo apt install libwayland-dev libxkbcommon-dev libxcb1-dev libxcb-randr0-dev \
  libfreetype-dev libharfbuzz-dev libfontconfig-dev libdbus-1-dev mesa-vulkan-drivers

# Arch Linux
sudo pacman -S wayland libxkbcommon libxcb freetype2 harfbuzz fontconfig dbus \
  vulkan-icd-loader mesa
```

Install `wgpu-native` v29 so `pkg/ui`'s `c_flags: ["-I/usr/local/include"]` and `ld_flags: ["-L/usr/local/lib", "-Wl,-rpath,/usr/local/lib"]` find it:

- Headers: `/usr/local/include/webgpu/webgpu.h` and `/usr/local/include/webgpu/wgpu.h`
- Library: `/usr/local/lib/libwgpu_native.so`

Without these desktop `-dev` headers and `wgpu-native`, `pkg/ui` still compiles in headless stub mode.

### Optional runtime & tests

| Purpose | Ubuntu / Debian (`apt`) | Arch Linux (`pacman`) |
|---|---|---|
| Local audio file tests (`sound/files/files_tests.blood`) | `ffmpeg` | `ffmpeg` |
| Open URLs / desktop integration | `xdg-utils` | `xdg-utils` |
| Folder picker dialog | `zenity` (or `kdialog`) | `zenity` (or `kdialog`) |
| Clipboard access | `wl-clipboard xclip xsel` | `wl-clipboard xclip xsel` |

```bash
# Ubuntu / Debian
sudo apt install ffmpeg xdg-utils zenity wl-clipboard xclip xsel

# Arch Linux
sudo pacman -S ffmpeg xdg-utils zenity wl-clipboard xclip xsel
```

## Build & Check Steps

1. Put the Blood toolchain on `PATH` (Linux equivalent of `env.sh`, without macOS Xcode variables):
   ```bash
   source env-linux.sh
   ```
2. Initialize / load the workspace store (once per checkout):
   ```bash
   blood load .
   ```
3. Run the CI-style Linux test & build checks:
   ```bash
   scripts/check-linux.sh
   # Or tests only (skip release build):
   scripts/check-linux.sh --skip-build
   ```
   This runs `blood test --frozen` for `vorbis`, `visuals`, `librespot`, `sound` (with a note when `ffmpeg` is missing), `soloist`, and `visuals.linux` (only when `visuals/linux/package.blood` exists), followed by `app/bloodify/build-linux.sh` unless `--skip-build` is passed.
4. Build the tarball-ready Linux release folder:
   ```bash
   app/bloodify/build-linux.sh
   ```
   Outputs `out/bloodify-linux/` containing:
   - `bloodify` (release binary built from `bloodify.main`)
   - `fonts/` (`app/bloodify/fonts/*.ttf` and `*.txt`)
   - `NOTICES.txt` (combined license notices)
   - `bloodify.png` and `bloodify.desktop` (copied from `packaging/` when present; otherwise prints a warning and continues)

## Run Steps

### Desktop

```bash
./out/bloodify-linux/bloodify
```

### Headless / automated

The app's `Mode` struct supports `quiet: true` without a window or speaker. From the workspace you can run the headless test harnesses:

```bash
blood test --frozen soloist
blood run bloodify.fake.main -- /tmp/bloodify-home SCENE MS [PNG]
blood run bloodify.shots.main -- /tmp/bloodify-shots
```

(The main `bloodify` binary does not currently expose CLI flags for headless mode; headless runs use `bloodify.fake.main` / `bloodify.shots.main` or `Mode { quiet: true, ... }`.)

## Proxy Environment Variables

Standard proxy environment variables apply to Linux HTTP/networking (`libcurl`):

- `HTTPS_PROXY` / `https_proxy`
- `HTTP_PROXY` / `http_proxy`
- `ALL_PROXY` / `all_proxy`
- `NO_PROXY` / `no_proxy`

Supported proxy URL schemes: `http://`, `socks5://`, `socks5h://`.

## Soloist Linux Shim (`soloist/linux/run.c`)

`soloist/package.blood` adds a `linux: Link` block alongside the untouched `macos: Link` block, compiling `soloist/linux/run.c` with `-std=c17 -O2 -Wall -Wextra` and `libs: []`.

Differences from `soloist/mac/run.c`:

- Defines `_DEFAULT_SOURCE` for strict `-std=c17` builds against glibc.
- Uses `<pty.h>` for `forkpty` instead of `<util.h>`.
- Uses `sysconf(_SC_OPEN_MAX)` (clamped to `[1024 fallback, 4096]`) instead of `getdtablesize()`.
- Implements `so_runs(pid, path, n)` via `readlink("/proc/<pid>/exe", ...)` instead of macOS `proc_pidpath`.
- On glibc >= 2.34 (including Ubuntu 24.04's glibc 2.39), `forkpty` lives in `libc.so.6` and links with `libs: []`. On older glibc (< 2.34), add `"util"` to `libs`.

## Known Spike Limits

- **No real Soloist binary test on Linux:** `soloist/install.blood` still points at the macOS arm64 tarball and `/usr/bin/codesign`. `soloist/linux/run.c` is verified via `clang` compilation, link check, and `blood test --frozen soloist`, not against a live Linux Soloist binary.
- **No process audio tap or mute:** macOS process audio capture/tap (`sound/mac/tap.m`) has no Linux equivalent in this spike.
- **No Metal visualizer on Linux:** `visuals.metal` is macOS-only; `visuals.linux` is checked only if present.
- **Out of scope:** lyrics overlay, menu-bar / system tray icon, and distro packaging (`.deb`, `.rpm`, AppImage, Flatpak, and `packaging/bloodify.{png,desktop}`).
- **Headless CI box gaps:** this spike environment does not have `ffmpeg`, Wayland/X11/XKB dev packages, FreeType/HarfBuzz/Fontconfig, D-Bus, `wgpu-native` v29, or a Vulkan ICD (`mesa-vulkan-drivers`) installed.
