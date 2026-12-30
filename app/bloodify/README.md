# Bloodify

Bloodify plays local files on Linux and streams Spotify music with Premium.

    app/bloodify/build-linux.sh

Run `out/bloodify-linux/bloodify`. Press V for the visualizer or Ctrl+K for commands.

## How it is put together

Five kinds of threads, which talk through channels only:

- the window: `state.blood` is everything it shows, `on.blood` is what happens, `draw/` draws it. It waits for nobody.
- the player (`player.blood`): a song's bytes through the decoder and the equalizer to the speaker, the next song right behind the last frame.
- the library (`spotify.blood`): the only one that talks with Spotify, over `librespot`.
- the visuals (`screen.blood`): draws on textures of its own and hands them to the window; it rests when nobody sees them.
- two workers for covers and files (`workers.blood`).

A change shows at once and is sent after. If Spotify refuses it, it is taken back here too (`model/library.blood`).

`linux/bloodify.c` provides MPRIS, tray integration, folder selection and clipboard access.

`canvas.blood` renders through WebGPU on Vulkan. The window receives RGBA pixels.

See the [Linux guide](linux/README.md) for data and cache paths.

## Tests

    blood test app/bloodify                              the model, the player to the frame, clicks and keys
    blood run bloodify.shots.main -- OUT                 pictures of every screen, without a window
    blood run bloodify.fake.main -- HOME SCENE MS [PNG]  the whole app without a window or a sound

The last one has a made-up library, or talks to the pretended Spotify of `librespot/fake` (see `pretend/fake.blood`).
