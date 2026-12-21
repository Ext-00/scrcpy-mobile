# Linux cross-compile via xtool — exploration (2026-12-21)

## Verdict

Feasible, but it is a build-system port, not a flag flip. xtool
(1.26 stable / 2.0 beta, actively maintained) builds SwiftPM
packages into signed iOS apps on Linux using a Darwin Swift SDK
extracted from a user-downloaded Xcode.xip. It does not build an
arbitrary .xcodeproj as-is on Linux, and has no actool/ibtool:
asset catalogs and storyboards are not compiled.

## What this app needs

Inventory of scrcpy-app: 29 Swift, 26 ObjC (.m), 27 headers,
1 launch storyboard, 3 asset catalogs, 4 targets (app,
LiveActivity widget extension, VNCClient framework, tests),
1 SwiftPM dependency (KeychainSwift 24), bridging header,
deployment target 15.0 (app) / 18.x (widget).

Static libs linked: scrcpy (porting), SDL3, FFmpeg (7 libs),
adb-full, vncclient, OpenSSL ssl/crypto, tsnet-forwarder (Go),
latency-tester. Frameworks: AVFoundation, AudioToolbox,
CoreBluetooth, CoreHaptics, CoreMotion, GameController,
VideoToolbox, SwiftUI, WidgetKit.

## Conversion work

1. **Libs cross-compile** (clang --target=arm64-apple-ios15
   -isysroot iPhoneOS.sdk, ld64.lld — both present in sandbox):
   - SDL3: CMake with a custom toolchain file (ios-cmake assumes
     Xcode); keep the two local SDL patches.
   - FFmpeg: configure --target-os=darwin cross, gas-preprocessor
     for arm64 asm, h264_slice colorspace patch.
   - adb-mobile, libvncclient: CMake cross.
   - OpenSSL: Configure ios64-cross with clang target flags.
   - tsnet-forwarder: Go GOOS=ios GOARCH=arm64 c-archive.
   - porting libscrcpy: CMake cross instead of ios.toolchain.
2. **App -> SwiftPM + xtool.yml**: SwiftPM cannot mix Swift and
   ObjC in one target, so split into Swift target + ObjC/C target
   with a module map; bridging header goes away. KeychainSwift
   stays a SwiftPM dependency. Widget via xtool appex support.
   VNCClient framework becomes a static target (or is dropped
   with the VNC feature).
3. **Resources**: asset catalogs -> loose PNGs + xtool iconPath;
   launch storyboard -> UILaunchScreen Info.plist dict;
   .strings/.lproj copied raw; scrcpy-server binary as resource.
4. **Sign/install**: xtool with free Apple ID (password login,
   private APIs; 7-day expiry, max 3 sideloaded apps) or paid
   API key. Install over USB via usbmuxd — that means rohits-pc
   with the iPhone plugged in, not this sandbox.

## Blockers / inputs needed

- **Xcode 27.1 .xip**: must be downloaded by the user from
  developer.apple.com with her Apple ID (license-gated, several
  GB). xtool extracts the iOS SDK from it. No SDK in sandbox now.
- Swift 6.4 Linux toolchain: not installed, installable
  (Ubuntu 24.04 sandbox is supported).
- Apple ID for signing (throwaway recommended by xtool for
  password mode), and USB access to the target iPhone.

## Estimate

Libs cross-compile: the long tail (adb-mobile and FFmpeg asm are
the risky ones). App SwiftPM split: mechanical but fiddly.
First unsigned .app that links: days of iteration, not hours.
Payoff: full local build/sign/install loop on rohits-pc, no Mac,
no CI minutes, no Hackintosh.

Cheaper intermediate: strip VNC + LiveActivity + Tailscale first.
That removes libvncclient, tsnet (Go), OpenSSL?, widget appex,
and a chunk of Swift/ObjC — the remaining app is much closer to
a plain SwiftPM package.
