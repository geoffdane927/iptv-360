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


## Local MP4 files on Xbox 360

Do not treat an `.mp4` extension as proof that the native console can decode the file. A public Xbox 360 homebrew implementation uses `IXMedia2XmvPlayer` for local WMV/ASF files through `XMedia2CreateXmvPlayer`; the supported path reported by that project is WMV3/VC-1 video with WMA audio. It does not establish arbitrary H.264/AAC MP4 support.

The desktop/browser preview can play local MP4 directly with the browser's HTML5 media stack. For native Xbox playback, add a conversion/import stage that produces a verified WMV/ASF profile and then passes the converted file to XMedia2. Keep the original MP4 untouched. Validate the actual output on both a real console and Xenia Canary before advertising compatibility.

Current status:
- Browser MP4 playback: implemented in `web/`.
- Native local WMV/ASF playback: integration not yet added to this repository.
- Native direct MP4 decoding: not implemented and not assumed to be supported.
- MP4-to-WMV conversion tool: planned.
