# Sensus Dashcam

Experimental native dashcam viewer for Volvo Sensus IHU 3.2, starting with Mangoal 4K Model A (Volvo S60/V60 2019–2022).

## Status: 0.1.19-beta (experimental playback)

- HEVC recording playback attempt: fetch up to 8 MiB / 6.5 seconds of the camera's TS data, remux up to six complete independent HEVC Main 8-bit pictures into a local MP4 (maximum 2 MiB, 2 fps, up to 3 seconds, no audio). The actual media backend is Qt Multimedia, using a local file instead of the camera's HTTP URL. The native H.264 path is unchanged. The local player does not receive camera network permission; the original parked gate and 15-second deadline remain in force. The app removes the temporary file when playback ends, and attempts cleanup on next start after an interrupted exit. The local backend may reject HEVC; **no software HEVC decoder is bundled**. A local MP4 created from the user's sample was validated with desktop FFmpeg; the IHU playback attempt is unverified.
- CI tests the exact bounded native MP4 writer with synthetic HEVC TS, then decodes all produced frames with FFmpeg on the runner. Private camera material is not included in the repository or release.

### Earlier 0.1.18 preparation

- HEVC recording preparation: read bounded MPEG-TS PES payloads, validate basic SPS dimensions/profile/bit depth and find random-access pictures (IRAP). The identical parser has extracted a complete keyframe from a 3840×2160 Main 8-bit test fragment; desktop FFmpeg decoded it. CI verifies the path using generated test video. **No HEVC software decoder is bundled for Windows CE**; recorded HEVC still cannot be displayed. The app does not allocate 4K decoder surfaces or change the device memory budget. The player explicitly displays unsupported codec status and remains open as an error card (not a retained picture). Existing H.264 playback, parked-only rules and deadlines are unchanged.
- Thumbnail retrieval tries the alternative documented read-only JPEG preview command 4002 if 4001 fails (same file URL and strict response bounds). Camera firmware support remains unknown; HEVC frame-derived thumbnails on IHU are not implemented.

- Double-buffered live preview keeps the last ready frame visible until the next is loaded. List up to 1024 validated recordings from the bounded camera response, sorted by timestamp newest first; append 24 older entries per Load more. Read-only native JPEG thumbnail requests use the file URL with `?custom=1&cmd=4001` (observed by open-nova-dash). No camera mode changes, no full-video fallback download. Each page loads up to 24 bounded JPEGs, retaining only the most recently loaded page's thumbnail images to limit memory. Unsupported HEVC recordings show an explicit codec message. HEVC playback is not implemented.

- Native playback: direct scoped TCP RTSP with interleaved RTP H.264 (single NAL, STAP-A, FU-A), or direct HTTP MPEG-TS with PAT/PMT and H.264 PES extraction. The Renesas OpenMAX decoder is used by a single bounded native worker. Native decoded frames are converted to a small in-memory BMP preview (up to 320×240, 4 fps); Qt image data URL support on IHU 3.2 is not yet verified. No frames are written to disk, and no Qt Multimedia transport is used. H.265, 4K, interlaced and non-8-bit/non-4:2:0 material are not supported in this initial decoder build; the safe maximum is 1920×1088 coded dimensions. Playback remains limited to the 15-second parked test. A small app-local startup marker prevents automatic decoder retry after an interrupted startup. Decoder hardware is shared; no automatic retry or fallback is attempted. HTTP redirects and chunked responses are not followed. TS parsing is deliberately bounded and supports ordinary 188-byte packets with in-packet PAT/PMT and PES headers. Recording playback timing/audio are not implemented yet.

- Temporary parked-only playback test: if the vehicle listener has never delivered any driving-status or disconnect event, the user must confirm the car is parked for each individual test. No persistent permission; known restriction, loss of a subsequently received valid signal, leaving the view, stop, or the 15-second deadline blocks/stops picture. This is a manual stationary confirmation, not a sensor measurement. Qt playback itself remains experimental and the silent tests have reported backend errors.

- Native vehicle listener starts on a dedicated worker at app startup, retries failed registration, and records callback slot counts. Silent live and first-recording media tests exercise Qt Multimedia without a video output or audio. A detected track and advancing position are not proof that frames have decoded or rendered. Ordinary picture permission requires a recent unrestricted vehicle event; the temporary confirmation above is a separate bounded test. Both tests retain the temporary destination restrictions and 15-second limit.

- Main view: Live View, Recordings, four-column text tiles and one collapsed diagnostic panel. The experimental player now uses the same verified temporary destination-scoped TCP access as recording discovery, after a recent unrestricted level-0 event or the explicit temporary parked confirmation above. Failed callback registration is retried in the native worker; event count and freshness are visible. A successful registration is not itself proof of a parked vehicle. Native playback remains unverified on hardware.

- Manual connection through normal Sensus Wi-Fi settings.
- Read-only Network topology snapshot using Windows CE GetIpAddrTable, GetBestRoute and GetBestInterface (when exported). Shows IHU interface addresses, selected route and next hop toward the dashcam. This does not inspect VCM routing or change any routes/firewall settings; source candidate is inferred from interface index.
- Enumerates private IPv4 gateways and lets you choose the dashcam gateway.
- Bounded HTTP GET / and RTSP OPTIONS requests, using the corresponding local adapter IP.
- Direct Mangoal test at 192.168.1.254 (confirmed router address); does not require gateway enumeration. Read-only Novatek version API and RTSP DESCRIBE probe for /novatek/sub, based on a protocol hypothesis. Touch/native acknowledgement counters distinguish QML event failures from network failures. No credentials or SSID stored.
- Native Sensus QtVictoriaIF registration for HTTP and RTSP, using the normal framework (no firewall changes). Explicit refusals are reported; a direct-socket comparison is still available. Same-transport requests are grouped under one registration; on a 10013/10060 before any response from the version, recording or stream endpoints, retry up to twice with growing delay. Explicit refusals stop that transport group, including late callbacks. Registration is released when changing protocol or on close. Combined diagnostics include the recording list and may take up to two minutes.
- For the registered Mangoal and scoped firewall tests: parse the video SDP, request interleaved RTP over TCP, resolve SDP session and track controls, try distinct advertised PLAY targets on 404/459/460, and check for a matching RTP video payload type, including interleaved packets before PLAY acknowledgement. Release the session on completion; best-effort TEARDOWN. No recording commands.
- Optional, isolated Qt Multimedia player test for the live RTSP URL and direct HTTP recording URLs. The installed Qt backend and codec support are unverified. If the optional module is missing, the native diagnostic page stays available. This is not the Plex FFmpeg decoder.
- Recordings: read-only GET command 3015, bounded 512 KiB response, at most 1024 validated MP4/MOV/AVI/TS paths. Displays bounded XML sample and FPATH count if no paths are accepted. Some firmware only lists files in playback mode; the app does not change mode or stop recording.
- Vehicle signal callback ABI from aaayd Plex 1.0.1 (GPL-3.0). Expired vehicle state denies picture and playback; if no status has ever arrived, the temporary confirmed parked test above is available. A recent Sensus level-0 unrestricted event permits a short test, and losing it stops playback. Hardware semantics and availability need verification. Always park the vehicle.
- Explicit Destination firewall test: a dynamic, outbound IPv4 WFP session with precisely two destination + TCP + port filters (192.168.1.254:80 and :554), based on Homebrew's WFP mechanism. Applies to any IHU app while active: the app-identity API is absent on the tested IHU, so this test deliberately limits by destination instead. All eight exports are inventoried; app identity is optional, the four Homebrew base APIs, memory release and at least one readback API are mandatory. The app supplies unique fixed rule GUIDs and prefers lookup by GUID, with numeric-ID lookup only as a readback fallback. Both the rule key and all scope conditions are verified. No probe runs if verification fails. Both rules must be read back and verified before probing. No broader fallback if the APIs or conditions are unavailable. Closes automatically on completion, stop, view change or 60-second timeout; failed close is reported and retried. No permanent firewall changes, Wi-Fi controls, telemetry, autostart, or DIM integration. Hardware support for the destination-scoped rules and the network path is unverified. The existing playback safety gate is unchanged.
- On one Mangoal Model A in a Volvo V60, both the version endpoint and RTSP DESCRIBE returned 200 with matching XML and video SDP. This does not yet prove video transport. The [Frogdash documentation](https://github.com/averyizatt/frogdash/blob/main/docs/dashcam.md) is a lead, not proof.

Only operate while parked. This build has not yet been tested on hardware. Unofficial software can damage the head unit. Do not install on IHU 3.0 or 3.1.

## Local development

Build and test on macOS, Linux or WSL2 without GitHub Actions: see [LOCAL-BUILD.md](LOCAL-BUILD.md). Run `python3.12 local-build.py` for the native package, or add `--test-only` for desktop regression tests only.

## Build and publish

Open [Actions](../../actions) and enable workflows if asked. Run **Build and publish Dashcam**. The build runs tests, cross-compiles for IHU 3.2 and validates a Homebrew store artifact. Successful builds on main automatically publish a new app version to this repository. Pull requests never publish. A manual run also publishes unless the publish checkbox is cleared. Increment Version and VersionName in app.conf for each update; older packages are preserved for rollback. No personal token required; GitHub Actions must be allowed to write contents. The store is non-discoverable; anyone with the repository name can add it.

After a successful publish, in Homebrew > Repositories > Add repository enter:

```
Josje92/SensusDashcam
```

Install Sensus Dashcam. Park, close CarPlay/phone dashcam app, join the dashcam Wi-Fi using regular Sensus settings, open the app in full view, tap Destination firewall test first; screenshot the WFP stage and connection results. Recordings also uses the temporary destination-only rules; Live View retains the normal registration path and safety gate; screenshot results, including the Touch/Native/Signal line. Gateway survey is optional. Restore your original Wi-Fi settings afterwards.

## Mac diagnostic

Connect to your dashcam Wi-Fi, find the router address and run:

```sh
python3 tools/camera_probe.py 192.168.169.1
```

Replace the example address with the actual router IP. A response (including 401 or 405) identifies a service but does not confirm the stream URL or playback.

## Next milestones

Confirm Mangoal protocol with live app traffic; choose playback transport and validate the Plex/other licensed decoder path; implement parked-only video with a verified vehicle-state signal (fail closed), recording listing and Wi-Fi connection restoration. Do not send unknown state-changing camera commands.

