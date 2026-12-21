# scrcpy v4.0 -> v5.1 upgrade baseline

Base correction: `main` was already on scrcpy **v4.0** (submodule
2322868, SDL3, FFmpeg 8.1.1, see docs/upgrade-v4.md), not v2.4.
This branch (`upgrade/scrcpy-5.1`) bumps it to **v5.1**
(submodule 3d624f8, 2026-12-12), covering v4.1, v5.0, v5.0.1, v5.1.

## What upstream changed that touches the porting layer

- v5.0 hardware decoding: new `hwdec.c`, `interop/` backends,
  `video_regulator.c` replaces `delay_buffer.c`, decoder becomes a
  threaded queue, codec-context allocation moves from demuxer.c to
  decoder.c, texture upload moves from texture.c into
  `interop_software.c`.
- v5.1: `sc_screen_handle_event()` returns bool; window size is in
  physical pixels; `--vd-name`.
- v4.1: VP8/VP9 encoders, `--ignore-video-encoder-constraints`,
  media scan after file push (server `TYPE_SCAN_FILE`).

## Decisions

- **Keep the iOS custom VideoToolbox path**, do not adopt upstream
  hwdec/interop rendering. Frames go to AVSampleBufferDisplayLayer
  via `decoder-porting.c`; SDL texture import is skipped in
  `texture-porting.c` (`sc_texture_prepare/update` hijacks).
  Upstream VideoToolbox interop requires a Metal SDL renderer and
  would double-render.
- Meson config therefore passes
  `-Dv4l2=false -Dvaapi=false -Dd3d11va=false -Dvideotoolbox=false`
  (`porting/Makefile` scrcpy-config) so `HAVE_VIDEOTOOLBOX` stays
  undefined and upstream hwdec remains in software mode.
  `--hwdec` accepts `auto`/`disabled` on iOS only.
- `demuxer-porting.c` deleted (its avcodec_alloc_context3 hijack
  moved into `decoder-porting.c`); upstream demuxer.c compiles
  directly.
- Server `Controller.java` patch rebased onto v5.1 (preserves
  TYPE_SCAN_FILE); `.patch` regenerated against v5.1.
- SDL 3.4.8 -> 3.4.22 (upstream v5.1 bundle). Both local SDL patch
  sites verified present at that tag.
- FFmpeg stays 8.1.1 for now: v5.1 meson only requires
  libavcodec >= 60.3, and the h264_slice.c colorspace patch is
  pinned to 8.1.1 context. Bump to 9.1 separately with a device
  test, since make-ffmpeg.sh only warns if that patch fails.
- CMake: added hwdec/interop/video_regulator sources, removed
  delay_buffer.c, fixed stale libSDL2.a -> libSDL3.a. egl.c is
  VA-API-only and not compiled on iOS.

## Verification status

Done on Linux (no Xcode/iOS SDK here): submodule + version pins,
diff audit of every hijacked signature against v5.1 headers,
server patch rebase, SDL patch-site check at 3.4.22.

NOT done: iOS compile, scrcpy-server rebuild (needs Android SDK +
JDK 17 paths in porting/Makefile), live device test.

## Live test matrix (needs Mac + iPhone + Android)

1. `make -C porting scrcpy-server` (SCRCPY_VERSION=5.1), confirm
   new server binary lands in scrcpy-app/ADBClient/.
2. Build libs (SDL 3.4.22, FFmpeg 8.1.1) + app in Xcode.
3. Pair Android 11+ wireless debugging, connect: video (h264/h265),
   audio, touch/scroll, clipboard both ways, Back/Home/Recents.
4. Check touch mapping carefully: v5.1 expresses window size in
   physical pixels — verify taps land where the picture is, in
   portrait/landscape and after rotation.
5. Background/foreground (VideoToolbox session invalidation),
   disconnect/reconnect in same process, screen-off control.
