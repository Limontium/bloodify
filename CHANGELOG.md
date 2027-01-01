# Yummysic 0.2.6

- Graphite brings a nearly black library and silver controls. Album Art retains its cover colors.
- Synchronized lyrics highlight the whole current line when the source provides line timestamps. Word and syllable markers enable the progressive highlight.
- Spotify Connect follows the active queue across Yummysic and the phone. Starting a Spotify playlist sends its playback context. Shuffle on a shared queue is handled by Spotify.
- If Spotify cannot confirm a requested queue, Yummysic reports it and retains the available playback fallback.

Quit Yummysic before upgrading. The Arch/Omarchy package is `yummysic-omarchy-0.2.6-5-x86_64.pkg.tar.zst`. Verify it with `SHA256SUMS` before installing with `pacman -U`. The portable Linux archive starts with `./yummysic/start`.
# Yummysic 0.2.5

First Linux release of Yummysic, an independent fork of Bloodify.

- A new bitten-disc icon, midnight palette and blue-to-pink playback progress.
- Press **V** for Album Art, **L** for lyrics and **O** for track timing in Album Art. Current and adjacent lines stay sharp. Upcoming lines blur progressively.
- Detailed timing from Better Lyrics and QQ, with Spotify fallback. The last successful source and timing adjustment are remembered per track. Local files support embedded Enhanced LRC and millisecond ID3 SYLT fragments.
- An x86_64 Arch/Omarchy package and Linux archive built from the same commit, with fonts, licenses, a launcher and wgpu-native 29.

## Upgrade

Quit Bloodify from the tray first. Download the package and SHA256SUMS from the same release. Run these commands in the download directory.

```bash
sha256sum --ignore-missing -c SHA256SUMS
sudo pacman -U ./yummysic-omarchy-0.2.5-1-x86_64.pkg.tar.zst
yummysic
```

Accept replacement of bloodify-omarchy when prompted. Existing Bloodify data directories and keyring entries are reused. Change any custom launch shortcuts to yummysic and playerctl selectors to yummysic.

For the archive, extract yummysic-0.2.5-x86_64.tar.gz and run ./yummysic/start. Both builds require a compatible Linux x86_64 runtime, Vulkan, PipeWire and WirePlumber. See the [Linux guide](https://github.com/Limontium/yummysic/blob/v0.2.5/app/bloodify/linux/README.md).

## Privacy and limitations

Automatic lyrics are enabled by default. Opening synchronized lyrics for Spotify tracks sends the title, artist, album and duration to Better Lyrics, including its QQ endpoint. Click **Auto on** to disable future automatic requests. Lyrics may be unavailable or belong to another version. Local files never use external lyrics lookup.

Spotify playback requires Premium and may be restricted for some accounts. Yummysic is independent of Spotify. Hardware performance and installation on a fresh Omarchy system still need broader testing.
