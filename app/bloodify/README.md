# Yummysic

Yummysic plays local files on Linux and streams Spotify music with Premium.

    app/bloodify/build-linux.sh

Run `out/yummysic-linux/yummysic`. Press V for Album Art, O for per-track lyrics timing in that view, or Ctrl+K for commands. The Lyrics sidebar also has timing controls.

## How it is put together

The following threads communicate through channels.

- the window: `state.blood` is everything it shows, `on.blood` is what happens, `draw/` draws it. It waits for nobody.
- the player (`player.blood`): a song's bytes through the decoder and the equalizer to the speaker, the next song right behind the last frame.
- the library (`spotify.blood`): the only one that talks with Spotify, over `librespot`.
- the Soloist helper (`solo.blood`) handles playback through Soloist.
- two workers for covers, external lyrics and files (`workers.blood`).

A change shows at once and is sent after. If Spotify refuses it, it is taken back here too (`model/library.blood`).

`linux/bloodify.c` provides MPRIS, tray integration, folder selection and clipboard access.

The desktop visualizer draws Album Art in `draw/stage.blood`. The web panel uses shader controls from `looks.blood`.

See the [Linux guide](linux/README.md) for data and cache paths.

## Tests

    blood test app/bloodify                              the model, the player to the frame, clicks and keys
    blood run bloodify.shots.main -- OUT                 pictures of every screen, without a window
    blood run bloodify.fake.main -- HOME SCENE MS [PNG]  the whole app without a window or a sound

The last one has a made-up library, or talks to the pretended Spotify of `librespot/fake` (see `pretend/fake.blood`).
