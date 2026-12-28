# Linux Desktop Packaging Notes

This directory contains freedesktop desktop integration assets for the Linux port of Bloodify.

## Files

- `bloodify.desktop` — freedesktop Desktop Entry v1.5 manifest (`Exec=bloodify`, `Icon=bloodify`, `MimeType=x-scheme-handler/spotify;`). Validated with `desktop-file-validate`.
- `bloodify.png` — 1024×1024 RGBA8 application icon rendered directly from `app/bloodify/pretend/icon.blood` via Blood's `image.png_encode`.

Install locally for the current user:

```bash
install -Dm644 packaging/bloodify.desktop ~/.local/share/applications/bloodify.desktop
install -Dm644 packaging/bloodify.png ~/.local/share/icons/hicolor/1024x1024/apps/bloodify.png
update-desktop-database ~/.local/share/applications 2>/dev/null || true
```

## MPRIS2 (D-Bus Media Controls) Status

Not yet wired into `app/bloodify/linux/bloodify.c` (out of scope for this spike).

### Environment Note

- `libdbus-1-dev` is **not** installed on Ubuntu 24.04 spike machines (only `libdbus-1.so.3` runtime is present).
- `gio-2.0` (`GDBus`, version 2.80.0) development headers **are** installed and should be used instead of `libdbus-1`.

### Recommended Integration Path (`GDBus`)

1. Link `app/bloodify/linux/bloodify.c` with `pkg-config --cflags --libs gio-2.0`.
2. Export object path `/org/mpris/MediaPlayer2` implementing:
   - `org.mpris.MediaPlayer2` (`Identity="Bloodify"`, `DesktopEntry="bloodify"`, `CanQuit`, `CanRaise`, `HasTrackList=false`, `SupportedUriSchemes=["spotify"]`).
   - `org.mpris.MediaPlayer2.Player` (`Play`, `Pause`, `PlayPause`, `Stop`, `Next`, `Previous`, `Seek`, `SetPosition`; properties `PlaybackStatus`, `Metadata` with `mpris:trackid`/`xesam:title`/`xesam:artist`/`xesam:album`/`mpris:artUrl`/`mpris:length`, `Position`, `Volume`, `CanControl`, `CanPlay`, `CanPause`, `CanSeek`, `CanGoNext`, `CanGoPrevious`).
3. Own well-known bus name `org.mpris.MediaPlayer2.bloodify` via `g_bus_own_name(G_BUS_TYPE_SESSION, ...)`.
4. Emit `org.freedesktop.DBus.Properties.PropertiesChanged` when playback state or track metadata changes, and forward incoming method calls into the existing Blood player command queue (matching the macOS `MediaPlayer` integration in `app/bloodify/mac/bloodify.m`).
