# Build and Install Guide: Terminus and Chiikawa (v2)

## 1. Projects and Apps

| Xcode project | Scheme / Target | Bundle ID | Purpose |
| --- | --- | --- | --- |
| `Terminus.xcodeproj` | `Terminus` | `com.0xjohnny.Terminus` | Upstream dynamic KASLR / kernel read-write validation app |
| `demo/Demo.xcodeproj` | `Chiikawa` | `moe.jabberwocky.chiikawa` | Custom app with custom icon, overlay image, and download prompt |
| `demo/Demo.xcodeproj` | `Demo` | `com.forcequit.demo` | Upstream Demo; v2 only adds the missing HWX template resources and keeps it for comparison |

“Chiikawa” in this document refers to the `Chiikawa` target in `demo/Demo.xcodeproj`.

## 2. Branch and Upstream Baseline

This repository uses the `v2` branch. It is based directly on upstream `Revealer-team/Terminus` `origin/main` (baseline `b13ceb9` at the time of this integration), and follows upstream for all kernel technical details:

- Kernel layout is derived automatically from the exact kernelcache.
- Models and carrier are selected from the live ANE CPU subtype and driver geometry.
- RemoteCall validates process, task, thread, and IPC layout from live kernel reads at runtime.
- Fixed-offset profiles are not loaded, and there is no runtime device whitelist table.

This branch keeps only auxiliary customizations: the Chiikawa icon/overlay/download UI, the missing HWX template resources in `demo/`, kernelcache download compatibility and fallback, compatibility with the older SDK, and local documentation/audit scripts.

```sh
git clone --branch v2 <REPOSITORY_URL> Terminus
cd Terminus
```

## 3. Requirements

- A Mac with Xcode and the command-line tools installed.
- The tested build environment for this repository:
  - Xcode 26.3
  - iPhoneOS 26.2 SDK
  - macOS 15.x (Darwin 24.6)
  - Deployment target: iOS 27.0
- `sources/krw/krw_sdk_compat.h` is imported through `sources/krw/krw_internal.h` and provides the iOS 27 `HOST_VM_INFO64` layout for older SDKs, so the project builds with Xcode 26.3. A warning that `IPHONEOS_DEPLOYMENT_TARGET` is newer than the installed SDK supports is expected.
- An iPhone/iPad connected to the Mac, unlocked and trusted.
- Developer Mode enabled on the device.
- An Apple Developer account and a usable signing Team ID. The repository's `project.pbxproj` does **not** contain `DEVELOPMENT_TEAM`, so specify it in the build command or in Xcode's signing settings.

### Supported devices and builds

Terminus and Chiikawa share the same upstream dynamic kernel backend; Chiikawa is no longer restricted to a single device. The table below lists the combinations with explicit real-device test records: the iPhone 17 row is this project's real-device test record, and the other rows are the hardware-validation combinations recorded in upstream `readme.md`.

| Device | iOS version | Build | Real-device test record |
| --- | --- | --- | --- |
| iPad mini (A17 Pro, `iPad16,1`) | 27.2.1 | `24B156` | Upstream Terminus hardware validation |
| iPhone 11 (`iPhone12,1`) | 27.2.1 | `24B156` | Upstream Terminus hardware validation |
| iPhone 11 Pro (`iPhone12,3`) | 27.2.1 | `24B156` | Upstream Terminus hardware validation |
| iPhone 11 Pro Max (`iPhone12,5`) | 27.2.1 | `24B156` | Upstream Terminus hardware validation |
| iPhone SE (2nd generation, `iPhone12,8`) | 27.0.1 | `24A446` | Upstream Terminus hardware validation |
| iPhone SE (2nd generation, `iPhone12,8`) | 27.2.1 | `24B156` | Upstream Terminus hardware validation |
| iPhone 17 (`iPhone18,3`) | 27.0.1 | `24A446` | This project's Terminus / Chiikawa real-device testing |
| iPhone 18 Pro (`iPhone19,2`) | 27.0.1 | `24A446` | Upstream Terminus and Demo RemoteCall hardware validation |
| iPhone Duo (`iPhone19,4`) | 27.1 | `24A94425` | Upstream Terminus hardware validation |

Real-device testing records currently cover only the device/build combinations above. Combinations not listed here have not received additional real-device testing, but they are not rejected by a hardcoded whitelist solely because they are absent. At runtime, support is determined from the exact kernelcache and the live ANE description; unknown combinations fail closed. Unverified combinations may therefore work or may fail and need to be confirmed on a physical device.

Support is tied to an **exact device model and exact OS build**, not just the iOS version, and kernelcache files must not be mixed between builds. iOS 27.3 fixes the related ANE parser and LZFSE bugs and is outside the supported range; iOS 26.x and iOS 18.x are not affected by this bug.

## 4. Check the Device

List connected devices and find the identifier used with `--device`:

```sh
xcrun devicectl list devices
```

This identifier is referred to as `<DEVICE_UUID>` below. You can also inspect device details:

```sh
xcrun devicectl device info details --device <DEVICE_UUID>
```

Optionally run the static audits first:

```sh
python3 tests/audit_static.py
python3 demo/tests/audit_static.py
```

## 5. Signing Notes

Replace `<TEAM_ID>` below with your Apple Developer Team ID, for example:

```sh
export TEAM_ID=ABCDE12345
```

If no provisioning profile exists yet on this Mac, open the relevant Xcode project once and select your Team under **Signing & Capabilities** for the target so Xcode can create a wildcard profile. Alternatively, add `-allowProvisioningUpdates` to the command line.

## 6. Build the Terminus App

```sh
xcodebuild -project Terminus.xcodeproj -scheme Terminus \
  -configuration Debug -destination generic/platform=iOS \
  -derivedDataPath build-Terminus \
  -allowProvisioningUpdates \
  DEVELOPMENT_TEAM=<TEAM_ID> build
```

Output:

```text
build-Terminus/Build/Products/Debug-iphoneos/Terminus.app
```

This upstream-based Terminus starts initialization automatically in `viewDidAppear`; `--auto` is no longer used. The header shows `Initializing kernel read/write.`, and the button moves through `INITIALIZING`, `READY` or `TRY AGAIN`, then back to `START` after stopping. Kernelcache download, KASLR derivation, and kernel initialization status appear in the app's text log. When the app enters the background, it attempts kernel-state cleanup through `sceneDidEnterBackground`.

## 7. Build the Chiikawa App

```sh
xcodebuild -project demo/Demo.xcodeproj -scheme Chiikawa \
  -configuration Debug -destination generic/platform=iOS \
  -derivedDataPath build-Chiikawa \
  -allowProvisioningUpdates \
  DEVELOPMENT_TEAM=<TEAM_ID> build
```

Output:

```text
build-Chiikawa/Build/Products/Debug-iphoneos/Chiikawa.app
```

The `Chiikawa` target shares all sources and all 12 HWX template resources with the upstream `Demo` target. The differences are that `Chiikawa` uses `demo/app/chiikawa/Info.plist`, its custom AppIcon, and `demo/app/chiikawa/revealer_squircle.png`. The upstream `Demo` target can still be built separately.

## 8. Install to the Device

```sh
xcrun devicectl device install app --device <DEVICE_UUID> \
  build-Terminus/Build/Products/Debug-iphoneos/Terminus.app

xcrun devicectl device install app --device <DEVICE_UUID> \
  build-Chiikawa/Build/Products/Debug-iphoneos/Chiikawa.app
```

## 9. Launch and Run

### Terminus App

The app initializes automatically when opened; no extra argument is needed:

```sh
xcrun devicectl device process launch --console --terminate-existing \
  --device <DEVICE_UUID> com.0xjohnny.Terminus
```

### Chiikawa

Tap `do it` to run manually, or launch the automatic full run with `--auto-run`:

```sh
xcrun devicectl device process launch --console --terminate-existing \
  --device <DEVICE_UUID> moe.jabberwocky.chiikawa --auto-run
```

Without `--auto-run`, the app waits at the initial `do it` button and may look stuck; that is expected.

Chiikawa also preserves the two upstream self-test arguments:

```sh
xcrun devicectl device process launch --console --terminate-existing \
  --device <DEVICE_UUID> moe.jabberwocky.chiikawa --krw-self-test

xcrun devicectl device process launch --console --terminate-existing \
  --device <DEVICE_UUID> moe.jabberwocky.chiikawa --rc-getpid-only
```

`--krw-self-test` initializes KRW, validates the active RemoteCall layout and socket carrier, restores state, and exits. `--rc-getpid-only` performs one SpringBoard `getpid` RemoteCall without creating the overlay and restores state before reporting the result.

A successful RemoteCall log contains lines such as:

```text
RC DUO CALL overlay=PASS ... restore=outer-run-loop
RC DUO PASS function=remote-call ... handler=cleared
```

The overlay remains on SpringBoard while the app exits. If the log contains:

```text
RC DUO CLEANUP ... reboot_required=1
```

or `Documents/bulk_session.open` survives after the run, kernel-side state was not fully restored. Perform a **full reboot** before running RemoteCall again. A respring of SpringBoard alone does not clear the retained kernel-side state.

## 10. kernelcache Download, Cache, and Fallback

Upstream dynamic derivation still requires a kernelcache that exactly matches the current device and build. A fresh installation does not bundle a kernelcache binary; the first cold run (`krw_init`) proceeds as follows:

1. It first checks the slide and derived-layout cache for the current boot binding at `Documents/krw-slide-cache.plist`. On a hit, it logs `KASLR and derived target cache accepted` and does not need the kernelcache for that boot.
2. On a miss, it checks whether the app bundle contains `kernelcache.<machine>-<build>` or `kernelcache`; if so, it logs `KASLR using bundled exact-build kernelcache`.
3. Otherwise it checks the exact-build cache in the app container:

   ```text
   Library/Caches/Kernelcaches/kernelcache.<machine>-<build>.im4p
   ```

   If the cache exists, it logs `KASLR using cached exact-build kernelcache`. If the cached image is rejected, it logs `KASLR cached kernelcache rejected; downloading a fresh copy` and downloads again.
4. When no cache exists, it logs `KASLR downloading exact <machine>/<build> kernelcache (board=<board>)` and uses `libgrabkernel2` / `partial` with HTTP Range requests to fetch `BuildManifest.plist` and the matching kernelcache from the Apple firmware CDN. It does **not** download the whole IPSW.
5. For iPhone 17 / iOS 27.0.1 / `24A446`, the downloaded IM4P file is:

   ```text
   kernelcache.iphone18,3-24A446.im4p
   23,390,449 bytes (~22.3 MiB)
   SHA-256: 594bb83a240f165b2f7494e442287c4957ac60b45034588cbffaf8bc7b88ae8f
   ```

   It comes from an approximately 11.9 GiB IPSW, but the app **only downloads the required metadata and kernelcache**.
6. After the download, the downloader requires the file to be at least 1 MiB. If fallback metadata applies and provides an exact size or SHA-256, those fields are also enforced (all fields are populated for iPhone 17 / `24A446`). `kslide_resolve` then validates the kernel UUID or `kern.version` before starting KASLR disclosure and target layout derivation.
7. The download stays cached in the app container under `Library/Caches/Kernelcaches/`. Uninstalling the app or clearing its container causes a fresh download.

If online firmware metadata lookup or the CDN download fails, or if the downloaded image fails validation, `sources/krw/krw.m` logs:

```text
KASLR kernelcache online lookup failed or image invalid; trying fallback firmware URL
```

and retries using downloader-only fallback metadata. The fallback metadata currently contains:

- `iPhone18,3 / 24A446`: board `V57AP`, exact Apple CDN IPSW URL, file size `23390449` bytes, and SHA-256;
- `iPhone19,2 / 24A446`: board `V63AP` and exact IPSW URL (no size/SHA-256 configured).

When `hw.target` is hidden, the matching fallback board is also used. This table is used only for kernelcache download and verification; it **does not select a kernel layout or exploit path and is not a runtime device profile**. The fallback contains no Apple firmware itself, only download locations and verification data. Invalid or too-small downloads are removed and logged as `KASLR kernelcache download failed`.

`third_party/partial` tolerates an omitted `Accept-Ranges` header: some CDN edges or proxies omit it on HEAD while still serving valid 206 responses. Only an explicit “does not support range requests” declaration is rejected; each ranged response is still strictly checked for HTTP 206.

Chiikawa displays the following while downloading:

```text
downloading kernelcache...
Downloading the required kernelcache.
Keep the app open.
```

Once the download finishes and KASLR disclosure starts, the title returns to `defeating kASLR...`. The root Terminus app reports download status in its text log and has no dedicated SwiftUI download prompt.

## 11. Troubleshooting

### `failed — reboot and try again`

Do a full reboot and retry. Also check:

- Whether the device model and OS build are in the supported combinations, and whether the kernelcache matches the exact build;
- Whether the network can reach `updates.cdn-apple.com` and the online firmware lookup service;
- Whether a fallback download retry needs more time to complete;
- Whether the log shows `KASLR kernelcache download failed`, a validation failure, or target derivation failure.

### The UI stays on `do it`

Chiikawa waits for a button press when launched without `--auto-run`; tap it manually or launch with `--auto-run`. Terminus starts initialization automatically after opening and normally does not wait at the initial button.

### Respring during RemoteCall

RemoteCall continuously occupies SpringBoard's main thread. On a freshly rebooted or busy device, the SpringBoard watchdog may terminate it and cause a respring. Reboot fully, let the system settle, and retry; after a respring, also do a full reboot before retrying.

### Cleanup state or reinstall

If `Documents/bulk_session.open` remains after the app exits, or the log reports `reboot_required=1`, perform a full reboot before retrying. Reinstalling creates a fresh app container, so the first-run kernelcache download will happen again.

### Deployment target warning during build

`IPHONEOS_DEPLOYMENT_TARGET` is iOS 27.0, while the iPhoneOS 26.2 SDK bundled with Xcode 26.3 declares support up to a lower version. The warning does not affect the build products and is expected.
