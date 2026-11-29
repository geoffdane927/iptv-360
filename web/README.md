# IPTV-360 web dashboard preview

This is a lightweight desktop/browser companion used to exercise the interface and local media features while the native Xbox 360 UI is developed.

## Run

Open `index.html` in a current desktop browser. No build step or server is required for local MP4 playback. For playlist URL loading, browsers may enforce CORS; if a provider does not allow cross-origin requests, import a downloaded M3U/M3U8 file instead.

## Working in this preview

- Responsive, high-DPI dashboard styling with smooth system/web fonts, gradients, rounded panels and controller-friendly large targets.
- Add multiple M3U/M3U8 HTTP(S) source links; they persist in browser local storage.
- Remove sources and load a saved playlist.
- Import an M3U/M3U8 file and parse channel names, groups, logos/TVG IDs and stream URLs.
- Search and select channels; streams are handed to the browser's HTML5 video element.
- Add local MP4/video files and play them directly with HTML5 video. Files are not uploaded; object URLs and file access are session-local.
- Search the local video list.

## Limitations

- This is **not** an Xbox 360 executable and its HTML/CSS renderer cannot run on the console.
- Browser playback depends on the browser's codecs, stream format, network policy and CORS headers.
- XMLTV programme guide parsing is not implemented yet. The Guide screen explicitly reports that it needs XMLTV data.
- Local files are not retained after the browser session ends; choose them again next time.
- For native Xbox 360 playback, the platform integration must use an Xbox-supported media path. Current XMedia2 homebrew examples use WMV/ASF; an MP4-to-console-compatible-WMV conversion step is required rather than assuming native MP4 decoding.
