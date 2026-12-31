# Lyrics timing in Album Art and the Lyrics sidebar

## Adjust the timing

Press L in the library to open the Lyrics sidebar. Timing controls appear below synchronized lyrics. Press V to open Album Art directly and O to toggle the timing controls. Use −100 and +100 to adjust the timing in 100 ms steps. Reset clears the adjustment. Positive values show lyrics earlier. The range is −5000 to +5000 ms.

Offsets are saved by track URI and shared between Album Art and the Lyrics sidebar. Reset removes the current track’s entry. The old global offset is ignored because it has no track identity. Moving a local file changes its URI. Clicking a line seeks with the inverse offset. The timing panel shows Word for a line with internal timing markers and Line for a whole-line highlight. In Word mode, both views show unsung text at 48% opacity and fill the sung portion in white. The Now Playing preview retains its original timing.

## Automatic timing and privacy

**Auto on** is the default. In the Lyrics sidebar or Album Art with lyrics visible, Yummysic requests Spotify lyrics and looks for detailed timing in the background. For a new track it tries Better Lyrics TTML first and then [QQ](https://lyrics-api-docs.boidu.dev/docs/providers) if the first request fails. It keeps Spotify available while waiting. The Now Playing preview alone, local files and the separate panel do not trigger this search.

Each request sends the Spotify song title, artist, album and rounded duration in seconds to the Better Lyrics API without account credentials. Select **Auto on** to turn automatic requests off. Both views share this preference. **Cancel** ignores a pending result for the current song. Neither action can retract data already sent. Select **Better Lyrics** or **QQ** to make a single manual request.

Yummysic remembers up to 512 track URIs and preferred sources in the saved settings. It tries the last successful source first and the other source once if needed. No lyrics or timing responses are saved. **Use Spotify** restores the original result and remembers that choice for the track. Choose an external source successfully to replace it. Temporary errors do not pin Spotify.

The source row shows the active provider. Both providers can omit their confidence score. When present it must be 90–100. Timings must fit the track, have ordered boundaries and include at least two timed fragments on one line. These checks cannot guarantee a matching release. Each response is limited to 512 KiB.

## Rendering and implementation

The active verse stays sharp. Both immediate neighbours come into focus as the scroll animation settles. Wrapped rows share one radius. A smoothstep curve increases blur between one and four verses away. Upcoming lines reach a larger radius (up to 6.8 logical pixels) than past lines (up to 4). The renderer distributes 12 pairs of samples around the centre and fades them in below a one-pixel radius. Manual scrolling disables blur until following resumes. See `verse_radius`, `soft_row` and `draw_verse` in `draw/right.blood`.

- `providers.blood` contains `try_auto_lyrics`, `request_source` and `remember_source`. The current request can retry once. The ticket changes on retries, cancellation and song changes. `store.blood` persists the source list and Auto setting.
- `better_payload` accepts raw TTML or up to five JSON wrapper levels. `qq_response` handles [QQ QRC](https://lyrics-api-docs.boidu.dev/docs/qrc-format). The `bl_qrc` entry in `linux/ttml.c` reads LyricContent and converts line and word durations into absolute boundaries before calling the shared Blood validator. Zero durations, overlapping word times and out-of-track boundaries are unsupported.
- `linux/ttml.c` reads timed paragraphs and non-overlapping timed spans with GLib. Each span contributes start and end byte boundaries, so highlighting pauses in gaps. Untimed wrapper spans are allowed. The metadata header and background spans marked x-bg are skipped. Unsupported or incomplete timings can cause a fallback.
- `on.blood` and `hear.blood` invalidate previous requests by ticket and keep late Spotify results for restoration. `main.blood` routes requests to `workers.blood`, away from the player thread. Tests in `providers.blood` use synthetic data.

## Timing sources

- [Spotify, #7](https://github.com/Limontium/yummysic/issues/7). For LINE_SYNCED lyrics, use startTimeMs and a valid endTimeMs within the line interval. A missing or zero end time falls back to the next start. The local simulator returns an empty syllables array. The [upstream librespot implementation](https://github.com/librespot-org/librespot/blob/dev/metadata/src/lyrics.rs) leaves syllable parsing as a TODO. The local self-test counts entries without printing lyrics. Their meaning on live accounts remains unverified.
- [Local files, #10](https://github.com/Limontium/yummysic/issues/10). Embedded Enhanced LRC markers and millisecond ID3 SYLT fragments with line breaks are supported. Repeated LRC lines retain the relative offsets of their markers. The player does not load separate .lrc files next to audio files.
- [Highlighting, #8](https://github.com/Limontium/yummysic/issues/8). Interpolate between markers using the measured width of wrapped text. Highlight the whole line if its internal timing markers are missing or invalid. A single span covering the entire line counts as line timing, even with an explicit end.
- [Calibration, #11](https://github.com/Limontium/yummysic/issues/11). Check pause, scrubbing, click-to-seek, reset and restart on both local files and Soloist.

## Verification

Run the following in Bash from the repository root.

```bash
source env-linux.sh
blood test app/bloodify app/wire sound librespot soloist vorbis --timeout 300
blood check app/panel
```

On Omarchy, compare five minutes of playback with lyrics visible and hidden. Record CPU usage, RSS, dropped frames and the delay after seeking. Keep account data and lyrics out of the report.
