# Development roadmap

## Core/data layer
- [x] Initial C++17 library structure
- [x] M3U/M3U8 parsing and regression tests
- [ ] Playlist metadata normalization and duplicate handling
- [x] Multi-server profile model and versioned local-file serialization format
- [ ] Xbox HDD/USB storage adapter and profile management UI
- [x] XMLTV programme parser, timezone-offset normalization, current/next lookup (portable core; native fetch/UI pending)

## Xbox 360 application
- [x] Portable main-menu destinations and wraparound navigation model
- [ ] Xbox controller input adapter (D-pad, A/B/X/Y, LB/RB, triggers, Start/Back)
- [ ] 720p-first dashboard renderer and focus visuals
- [x] Native multi-profile editor and playlist refresh action
- [x] Native channel list, name search and persistent profile-scoped favorites; category filtering pending
- [x] Native XMLTV now/next details; full schedule grid pending
- [ ] Dedicated HDD/USB storage adapter (current `game:` file paths are unverified)

## Networking and playback
- [x] Native HTTP/HTTPS playlist and XMLTV download via XenosWorks curl/Mbed TLS (timeouts, redirects, body limits; device test pending)
- [x] TLS 1.2 dependency path integrated via XenosWorks Mbed TLS; console certificate/runtime verification pending
- [x] Portable playback lifecycle, URL validation, media-kind detection, state/error reporting, and backend interface
- [x] Portable manual/automatic quality settings, persisted configuration, adaptive resolution ceiling policy and regression tests\n- [ ] Connect adaptive quality policy to measured stream throughput, buffer health and decoder frame rate\n- [ ] Stream capability probing and useful error messages
- [ ] HLS and MPEG-TS feasibility spike on real 360 and Xenia Canary
- [ ] Xbox/Xenia demuxer-decoder backend after codec/container tests

## Test policy
Every portable parser/data feature gets desktop tests. Platform features need separate real-console and Xenia test notes. Do not mark a stream format supported until it has been tested end-to-end with a legal sample stream.

## Important technical risk

The Xbox 360 is not a modern PC: memory, CPU, available TLS stacks, hardware decode paths, and supported codecs constrain what can play. M3U parsing is straightforward; arbitrary HLS streams and modern H.264/AAC profiles are not guaranteed. The app should distinguish playlist support from actual stream playback support instead of claiming all URLs will work.


## Dashboard and local video milestone

| Area | Status |
|---|---|
| Responsive modern dashboard UI | Implemented in desktop/browser preview |
| Multiple saved playlist URLs | Implemented in browser preview |
| M3U/M3U8 file import and channel list | Implemented in browser preview |
| Browser stream handoff and local MP4 playback | Implemented; browser codec/CORS limitations apply |
| XMLTV current/next programme guide | Portable parser plus native fetch and now/next screens; device verification pending |
| Native Xbox 360 dashboard renderer | Implemented in source; native build/runtime verification pending |
| Native Xbox local MP4 playback | Requires conversion to an Xbox-supported WMV/ASF format, then XMedia2 playback integration |


## Native Xbox 360 graphical dashboard milestone

| Area | Status |
|---|---|
| XenosWorks xsdk native target and XEX packaging configuration | Added; local cross-build not yet verified |
| 720p GPU presentation loop | Implemented in native entry point |
| UI font | ImGui compiled-in default font; no external asset needed |
| Rounded panels, gradient hero, navigation sidebar and status bar | Implemented |
| Xbox controller navigation and Back/B behavior | Implemented through ImGui-XSDK backend |
| Sources page | Native multi-profile add/edit/delete UI and profile serialization added; device file I/O unverified |
| Live TV | M3U download, channel list, search and XMLTV now/next connected |
| Favorites | Persistent per-profile favorites and screen connected |
| Settings | Persistent theme presets, custom accent/background/sidebar/panel colors, rounding, scale, compact spacing, and manual/automatic video-quality controls |
| Guide | Native full schedule grid still pending |
| Playlist download and basic channel browser | HTTP/HTTPS fetch, M3U parse, search and group filter implemented; device test pending |
| XMLTV now/next | Native fetch and now/next display implemented; device test pending |
| Native stream playback | Not yet integrated; quality policy/UI exists but cannot change a live stream until a demuxer/decoder backend reports metrics and supports rendition switching |
