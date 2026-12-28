# Linux Desktop Packaging Notes

This directory contains freedesktop desktop integration assets for the Linux port of Bloodify.

## Files

- `bloodify.desktop` — freedesktop Desktop Entry v1.5 manifest (`Exec=bloodify`, `Icon=bloodify`, `MimeType=x-scheme-handler/spotify;`). Validated with `desktop-file-validate`.
- `bloodify.png` — 512×512 RGBA8 application icon (downscaled from 1024×1024 RGBA8 rendered from `app/bloodify/pretend/icon.blood`, 139 KB → 58 KB).

Install locally for the current user:

```bash
install -Dm644 packaging/bloodify.desktop ~/.local/share/applications/bloodify.desktop
install -Dm644 packaging/bloodify.png ~/.local/share/icons/hicolor/512x512/apps/bloodify.png
update-desktop-database ~/.local/share/applications 2>/dev/null || true
```

## MPRIS2 (D-Bus Media Controls) Status

Implemented in `app/bloodify/linux/bloodify.c` using GDBus (`gio-2.0`), pending live verification on a desktop session with D-Bus (missing session bus is a graceful no-op).

- Bus name: `org.mpris.MediaPlayer2.bloodify`
- Object path: `/org/mpris/MediaPlayer2`
- Interfaces:
  - `org.mpris.MediaPlayer2` (`Raise`, `Quit` no-op, `CanQuit=false`, `CanRaise=true`, `HasTrackList=false`, `Identity="Bloodify"`, `DesktopEntry="bloodify"`, `SupportedUriSchemes=["spotify"]`)
  - `org.mpris.MediaPlayer2.Player` (`PlayPause`, `Play`, `Pause`, `Stop`, `Next`, `Previous`, `Seek`, `SetPosition`; `Seeked` signal; `PlaybackStatus`, `Metadata` with `mpris:trackid`, `mpris:length`, `xesam:title`, `xesam:artist`, `xesam:album`; `Position`; `PropertiesChanged` emitted on track/state updates)
- `mpris:artUrl` is not yet exported (album art RGBA bytes stay in memory only).
