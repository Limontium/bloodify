# Linux-bloodify v0.1 — release notes

First Linux build of this fork of [awesamarth/bloodify](https://github.com/awesamarth/bloodify)
(MIT). The Mac app is upstream's work; this fork adds a Linux platform layer
beside it and does not change Mac behavior.

## What works

- The full window renders on Arch Linux (Wayland/XCB via Blood's `ui`
  package, wgpu-native v29).
- Local files play through PipeWire, without any account. WAV and FLAC are
  decoded natively.
- Linux platform services: HTTPS/WebSocket via libcurl (proxy environment
  variables honored, http and socks5), secrets in libsecret with a
  mode-0600 file fallback, XDG cache/config paths, clipboard, `xdg-open`.
- A CPU visualizer (`visuals.linux`) and a `.desktop` file/icon (512×512 RGBA, 58 KB) are included.
- Linux UI icons are drawn as font-independent vector shapes (`ui.canvas`), shortcut labels use `Ctrl+` / `F11` / `Del` (e.g., `Ctrl+L` for search), and empty timed-lyric placeholders use Geist-present `•••` — **build- and test-checked headlessly; live render verification on Arch Linux pending**.
- Persisted `"On This Mac"` local-playlist names migrate automatically to `"On This Computer"` on Linux load (`recall` / `side_here` / `restore`) without losing tracks — **unit-tested headlessly**.
- CPU visualizer pixel upload to the window (`upload_image` / `release_image`, BGRA8→RGBA8, max side 480 px) is **implemented, pending live verification** on a desktop session.
- MPRIS2 D-Bus media keys and metadata (`org.mpris.MediaPlayer2.bloodify` via GDBus/`gio-2.0`; missing session bus is a graceful no-op) are **implemented, pending live verification** on a desktop session. (`mpris:artUrl` is not yet exported.)

## What does not work yet

- Spotify playback has not been tested on Linux with a real account. It
  needs Spotify Premium; local files need no account.
- This is an unofficial client: it talks to Spotify the way Spotify's own
  apps do, not through a public player interface. That may break Spotify's
  terms, it can stop working any day, and what Spotify does with an account
  that uses it is up to them.
- Local AAC/ALAC/AIFF decoding is not in this build (honest errors,
  no fake playback). WAV, FLAC, and MP3 (via vendored `minimp3`) decode locally.
- Visualizer window rendering and live MPRIS2 media keys are implemented in code
  but have only been compile-/build-checked headlessly; live desktop
  verification is still pending.

## Measured numbers

Measured on Arch Linux on a laptop with 4 GB of RAM. Memory is resident set
size from:

    ps -o rss= -C bloodify

| | |
| --- | --- |
| Binary | 6.7 MiB |
| Whole bundle | 7.4 MB |
| RSS, window open | 16180 KiB (about 16 MB) |
| RSS, playing a local FLAC file | 41240 KiB (about 40 MB) |

These are single measurements on one machine, not guarantees.

## Tests

On the build box (Ubuntu 24.04 x86-64, Blood 0.0.23):

- `blood check` ok
- `librespot` 29/29, `vorbis` 23/23
- `sound` 29/35 — the 6 failures are the missing `ffmpeg` on that box
- Full Linux build passes; bundle 7.7M there

On the Arch laptop: `blood check` clean, `vorbis` 23/23, window opens,
local FLAC playback works.

## Build it

See [docs/linux.md](linux.md) for dependencies and the Arch quickstart.
Blood is pinned to 0.0.23; newer releases rename APIs this code still uses.

## Next steps

- Live-verify MPRIS2 media keys and CPU visualizer rendering on Arch Linux
- Export `mpris:artUrl` album art for MPRIS2 clients
- Internet radio (free, no account) as another local-first source
- Test Spotify playback with a real Premium account
