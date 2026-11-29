# Development roadmap

## Core/data layer
- [x] Initial C++17 library structure
- [ ] M3U/M3U8 parsing and regression tests
- [ ] Playlist metadata normalization and duplicate handling
- [x] Multi-server profile model and versioned local-file serialization format
- [ ] Xbox HDD/USB storage adapter and profile management UI
- [ ] XMLTV parser, timezone handling, current/next programme lookup

## Xbox 360 application
- [x] Portable main-menu destinations and wraparound navigation model
- [ ] Xbox controller input adapter (D-pad, A/B/X/Y, LB/RB, triggers, Start/Back)
- [ ] 720p-first dashboard renderer and focus visuals
- [ ] Server manager and playlist refresh screens
- [ ] Channel browser, categories, search, favorites
- [ ] EPG now/next panel and schedule grid
- [ ] Storage adapter for HDD/USB configuration

## Networking and playback
- [ ] HTTP playlist download with timeout, size limits, redirect handling
- [ ] TLS capability investigation on the selected Xbox runtime
- [x] Portable playback lifecycle, URL validation, media-kind detection, state/error reporting, and backend interface
- [ ] Stream capability probing and useful error messages
- [ ] HLS and MPEG-TS feasibility spike on real 360 and Xenia Canary
- [ ] Xbox/Xenia demuxer-decoder backend after codec/container tests

## Test policy
Every portable parser/data feature gets desktop tests. Platform features need separate real-console and Xenia test notes. Do not mark a stream format supported until it has been tested end-to-end with a legal sample stream.

## Important technical risk

The Xbox 360 is not a modern PC: memory, CPU, available TLS stacks, hardware decode paths, and supported codecs constrain what can play. M3U parsing is straightforward; arbitrary HLS streams and modern H.264/AAC profiles are not guaranteed. The app should distinguish playlist support from actual stream playback support instead of claiming all URLs will work.
