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
- A CPU visualizer and a `.desktop` file/icon are included.

## What does not work yet

- Spotify playback has not been tested on Linux with a real account. It
  needs Spotify Premium; local files need no account.
- This is an unofficial client: it talks to Spotify the way Spotify's own
  apps do, not through a public player interface. That may break Spotify's
  terms, it can stop working any day, and what Spotify does with an account
  that uses it is up to them.
- No MPRIS/media-key integration yet.
- The visualizer's pixels are not connected to the window yet.
- Local MP3/AAC/ALAC/AIFF decoding is not in this build (honest errors,
  no fake playback).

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

- `librespot` 29/29, `vorbis` 23/23
- `sound` 28/34 — the 6 failures are the missing `ffmpeg` on that box
- Full Linux build passes; bundle 7.7 MB there

On the Arch laptop: `blood check` clean, `vorbis` 23/23, window opens,
local FLAC playback works.

## Build it

See [docs/linux.md](linux.md) for dependencies and the Arch quickstart.
Blood is pinned to 0.0.23; newer releases rename APIs this code still uses.

## Next steps

- MPRIS media keys
- Connect the visualizer to the window
- Internet radio (free, no account) as another local-first source
- Test Spotify playback with a real Premium account
