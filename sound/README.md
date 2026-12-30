# sound

An equalizer, local files as samples, and PipeWire output. Samples are interleaved stereo `f32` at 44,100 Hz everywhere.

```blood
provide { sound.Linux } {
    let song = sound.File.open("song.mp3")?     // MP3, AAC, ALAC, FLAC, WAV, AIFF
    defer song.close()
    let speaker = sound.Speaker.open(sound.ROOM)?   // paused; room for 200 ms
    defer speaker.close()
    let eq = sound.Eq.new()
    eq.set_preset(.Bass)

    let block: Vec<f32> = Vec.filled(4096, 0.0)
    let n = song.read(mut block)?               // frames; 0 at the end
    eq.process(mut block.items.slice_mut(0, n * 2))
    let took = speaker.write(block[..n * 2])    // never waits; write the rest later
    speaker.resume()
    let at = speaker.heard()                    // frames really heard
}
```

- **`eq/`** is pure: ten bands (31 Hz to 16 kHz), a preamp, twelve presets, and a limiter behind them. Bands glide, so
  nothing clicks. Flat changes no bit. `Curve.response_db(hz)` is the curve to draw.
- **`files/`** reads WAV, MP3 and FLAC using the Linux backend.
- **`speaker/`**: `write`, `pause`, `resume`, `flush`, `finish`, `volume`, `heard`, `state`. After a seek or for another
  song: `flush`, then write. `heard` counts from the last flush. At the end of the last song: `finish`.
- **`tap/`** is another process's sound, for playing through Spotify's Soloist: taken before it is heard, passed through
  the equalizer and speaker. PipeWire routes the stream.
- **`tone/`** is all that on the command line: `blood build tone.main -o tone && ./tone --help`.

## Good to know

- What is written to the speaker is heard after what already waits there. So the equalizer answers that much later:
  give `Speaker.open` less room for quicker, more for safer.
- `volume` is a plain factor. For a slider, its square or cube feels even.
- `File`, `Speaker` are linear: the compiler asks for `close`.
- Folder scans estimate duration from headers.

## Checks

Run `blood test sound` with FFmpeg installed and `sound/linux/check.sh` for the native backend.
