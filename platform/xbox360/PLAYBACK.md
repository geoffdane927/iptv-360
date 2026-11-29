# Xbox 360 playback backend

The portable PlaybackEngine owns stream lifecycle, state reporting, URL validation, and seek policy. A platform backend implements `PlaybackBackend` and owns network I/O, demuxing, decoding, audio, and video presentation.

No decoder is claimed to be implemented by this interface alone. Before selecting an Xbox implementation, test the exact XDK/xsdk-gcc runtime and Xenia Canary against licensed sample media:

- MPEG-TS carrying H.264/AAC
- HLS media playlists and master playlists
- MP4 H.264/AAC
- WMV/VC-1 if the chosen runtime exposes a usable native path
- HTTP and HTTPS, redirects, user-agent headers, and buffering behavior

The backend must:
1. Return a useful error from open() when the URL, transport, container, or codec is unsupported.
2. Avoid unbounded buffering; cap playlist, segment, and packet queues.
3. Keep network reads cancellable so stop() cannot hang the UI.
4. Report Buffering, Playing, Paused, Failed, and Stopped accurately from poll().
5. Handle stream discontinuities and reconnects without blocking the render/input thread.
6. Release decoder, audio, video, and network resources on stop().

Do not put provider credentials in logs. Do not commit personal playlist URLs or test streams.
