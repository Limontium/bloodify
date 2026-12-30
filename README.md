# Bloodify

A Spotify player for Linux. It plays your Spotify library and the songs on your computer, and turns into a full-window visualizer.

It is written in [Blood](https://blood-lang.org), including the Spotify connection and the Ogg Vorbis decoder. The parts for sound output, media keys and credential storage use C with PipeWire, MPRIS and libsecret.

![Home](docs/home.jpg)

> **Unofficial.** Bloodify is not made by, for or with Spotify. It talks to Spotify the way its own apps do, not through a public interface for players. That may break Spotify's terms, it can stop working any day, and what Spotify does with an account that uses it is up to them. Use it at your own risk.

## What you need

- Linux x86-64 with Wayland or X11, Vulkan and PipeWire with WirePlumber.
- Spotify Premium for Spotify's songs. Songs on your computer play without an account.

### Some accounts cannot play

Spotify is closing the way Bloodify gets songs, account by account. Every player built on librespot has [the same problem](https://github.com/librespot-org/librespot/issues/1649). On an account it has reached, you can sign in and see your library, but Spotify's songs don't play, even with Premium. It isn't a ban, and Spotify's own apps keep working.

Bloodify finds out as you sign in, says so, and offers another way: **Settings › Soloist**. Songs then play through [Spotify Soloist](https://developer.spotify.com/documentation/soloist), a small helper from Spotify that runs in the background, while you stay in Bloodify. You set it up once:

1. Make a free key on [Spotify's page](https://developer.spotify.com/dashboard/soloist) and copy it. Bloodify takes it from the clipboard as you come back, or you paste it. It stays in your keyring or a private file.
2. Bloodify downloads Soloist from Spotify.
3. Choose "Bloodify" once among the devices in Spotify, in the app or the web player.

It needs Premium, takes some more memory, and Spotify may refuse single accounts there too.

## Install

See the [Linux build instructions](app/bloodify/linux/README.md) for Arch and Ubuntu. Run `out/bloodify-linux/bloodify` after building.

## What it does

![A playlist](docs/playlist.jpg)

- Your playlists and folders, Liked Songs, albums, artists and podcasts; Made for you
- Search from every page, with results as you type, narrowed to songs, artists, albums, playlists or podcasts
- Make, rename, reorder and delete playlists; add and remove songs; drag and drop; undo with Ctrl+Z
- Sort a list by its column titles, and find in it
- A queue you can reorder, repeat, song radio; shuffle for what plays, or set for a single playlist or album
- Lyrics that follow the song, when Spotify has them; scroll through them, click a line to go there
- A ten-band equalizer with presets
- Local MP3, FLAC and WAV playback
- Media keys, MPRIS and a system tray icon
- Five visuals that follow the music, and your own: each is one small text file. They contain fast, flashing light

It does not control or play on other devices, and it has no offline downloads. Songs you heard are kept on the disk as Spotify sent them, at most 500 MB, but playing them still needs a connection.

![The visualizer](docs/visualizer.jpg)

![Lyrics](docs/lyrics.jpg)

The library in these pictures is made up.

## Keys

| | |
| --- | --- |
| Space | play and pause |
| Ctrl+← Ctrl+→ | the song before, the next song |
| ← → | 5 seconds back, 5 on |
| Ctrl+↑ Ctrl+↓ | louder, quieter |
| Ctrl+K | every command, every playlist |
| Ctrl+L or / | search |
| Ctrl+F | find in this list |
| V | the visualizer, and back |
| L Q E P | lyrics, queue, equalizer, now playing |
| S R M | shuffle, repeat, mute |
| A | add the song to a playlist |
| Ctrl+N | new playlist |
| Ctrl+[ Ctrl+] | back, forward; the side buttons of a mouse too |
| Ctrl+Z Ctrl+Shift+Z | undo, redo |
| Ctrl+1 Ctrl+3 Ctrl+4 | Home, Liked Songs, On This PC |
| Ctrl++ Ctrl+− Ctrl+0 | larger, smaller, as it was |
| F11 | full screen |
| ? | all keys |

## What is kept, and where

- The sign-in uses Secret Service with a private file fallback. Settings and cached data use the XDG directories described in the [Linux guide](app/bloodify/linux/README.md).

There are no statistics and no trackers. The app talks to Spotify's servers only.

To remove everything: sign out in Settings, delete the app and those two folders.

## Architecture

[app/bloodify](app/bloodify/README.md) tells how the app is put together. The parts are packages of their own: [librespot](librespot/README.md) (Spotify), [vorbis](vorbis/README.md) (the decoder), [sound](sound/README.md) (speaker, equalizer, local files) and [visuals](visuals/README.md).

## Licence and thanks

MIT, see [LICENSE](LICENSE). The Spotify part is a rewrite of [librespot](https://github.com/librespot-org/librespot) and learned from [Spotifast](https://github.com/crmne/spotifast), [Psst](https://github.com/jpochyla/psst) and [SpotifyScraper](https://github.com/AliAkhtari78/SpotifyScraper). [NOTICE](NOTICE) names everything it is built from.

Spotify is a trademark of Spotify AB.
