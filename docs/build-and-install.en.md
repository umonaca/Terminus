# Build and Install Guide: Terminus and Demo (Chiikawa)

## 1. Projects and Apps

| Xcode project | Scheme / Target | Bundle ID | Purpose |
| --- | --- | --- | --- |
| `Terminus.xcodeproj` | `Terminus` | `com.0xjohnny.Terminus` | Terminus kernel read/write and KASLR validation app |
| `demo/Demo.xcodeproj` | `Chiikawa` | `moe.jabberwocky.chiikawa` | RemoteCall SpringBoard overlay demo app with custom icon and overlay |

## 2. Requirements

- A Mac with Xcode and the command-line tools installed.
- The tested build environment for this repository:
  - Xcode 26.3
  - iPhoneOS 26.2 SDK
  - macOS 15.x (Darwin 24.6)
  - Deployment target: iOS 27.0
- `sources/krw/krw.m` includes a guarded compatibility shim for older SDKs, so it builds with Xcode 26.3. A warning that `IPHONEOS_DEPLOYMENT_TARGET` is newer than the installed SDK supports is expected.
- An iPhone/iPad connected to the Mac, unlocked and trusted.
- Developer Mode enabled on the device.
- An Apple Developer account.
- Your own Team ID for signing. The repository's `project.pbxproj` does **not** contain `DEVELOPMENT_TEAM`, so specify it in the build command or in Xcode's signing settings.

### Supported devices and builds

Support is tied to an **exact device model and exact OS build**, not just the iOS version, and kernelcache files must not be mixed between builds. The two apps have different supported ranges.

**Terminus App** (`Terminus.xcodeproj`; verified combinations listed in `readme.md`):

| Device | iOS version | Build |
| --- | --- | --- |
| iPad mini (A17 Pro, `iPad16,1`) | 27.2.1 | `24B156` |
| iPhone 11 (`iPhone12,1`) | 27.2.1 | `24B156` |
| iPhone 11 Pro (`iPhone12,3`) | 27.2.1 | `24B156` |
| iPhone SE (2nd generation, `iPhone12,8`) | 27.0.1 | `24A446` |
| iPhone SE (2nd generation, `iPhone12,8`) | 27.2.1 | `24B156` |
| iPhone 17 (`iPhone18,3`) | 27.0.1 | `24A446` |
| iPhone 18 Pro (`iPhone19,2`) | 27.0.1 | `24A446` |
| iPhone Duo (`iPhone19,4`) | 27.1 | `24A94425` |

**Demo / Chiikawa App** (`Chiikawa` target in `demo/Demo.xcodeproj`; RemoteCall combination verified on the current physical device):

| Device | iOS version | Build |
| --- | --- | --- |
| iPhone 17 (`iPhone18,3`) | 27.0.1 | `24A446` |

This document lists only the combinations verified on the current physical device.

Unsupported combinations fail closed. iOS 27.3 fixes the ANE bug and is outside the supported range.

## 3. Clone the Repository and Check the Device

```sh
git clone --branch feat/iphone18,3-24a446 <REPOSITORY_URL> Terminus
cd Terminus
```

List connected devices and find the identifier used with `--device`:

```sh
xcrun devicectl list devices
```

This identifier is referred to as `<DEVICE_UUID>` below. You can also run:

```sh
xcrun devicectl device info details --device <DEVICE_UUID>
```

Optionally run the static audits first:

```sh
python3 tests/audit_static.py
python3 demo/tests/audit_static.py
```

## 4. Signing Notes

Replace `<TEAM_ID>` below with your Apple Developer Team ID, for example:

```sh
export TEAM_ID=ABCDE12345
```

If no provisioning profile exists yet on this Mac, open the relevant Xcode project once and select your Team under **Signing & Capabilities** for the target so Xcode can create a wildcard profile. Alternatively, add `-allowProvisioningUpdates` to the command line.

## 5. Build the Terminus App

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

Terminus is the kernel primitive validation app. Its button is `RUN TESTS`; pass `--auto` to start automatically. On first launch it also checks/downloads the exact-build kernelcache through `sources/krw`, with status shown in the app log/console.

## 6. Build the Chiikawa App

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

## 7. Install to the Device

```sh
xcrun devicectl device install app --device <DEVICE_UUID> \
  build-Terminus/Build/Products/Debug-iphoneos/Terminus.app

xcrun devicectl device install app --device <DEVICE_UUID> \
  build-Chiikawa/Build/Products/Debug-iphoneos/Chiikawa.app
```

## 8. Launch and Run

### Terminus App

Tap `RUN TESTS`, or launch automatically with `--auto`:

```sh
xcrun devicectl device process launch --console --terminate-existing \
  --device <DEVICE_UUID> com.0xjohnny.Terminus --auto
```

### Chiikawa

Tap `do it`, or launch the automatic full run with `--auto-run`:

```sh
xcrun devicectl device process launch --console --terminate-existing \
  --device <DEVICE_UUID> moe.jabberwocky.chiikawa --auto-run
```

Without `--auto-run`, the app waits at the initial `do it` button and may look stuck; that is expected.

A successful RemoteCall log contains:

```text
RC DUO CALL overlay=PASS ... restore=outer-run-loop
RC DUO PASS function=remote-call ...
```

The overlay remains on SpringBoard while the app exits. The log also reports:

```text
RC DUO CLEANUP ... reboot_required=1
```

Perform a **full reboot** before running RemoteCall again. A respring of SpringBoard alone does not clear the retained kernel-side state.

## 9. kernelcache Download, Cache, and Fallback

A fresh installation does not bundle a kernelcache binary. During the first `krw_init`, the app needs a kernelcache that exactly matches the current device and build:

1. It first checks for a local slide cache or cached kernelcache.
2. If missing, it uses `libgrabkernel2` / `partial` with HTTP Range requests to fetch `BuildManifest.plist` and the matching kernelcache from the Apple firmware CDN.
3. For iPhone 18,3 / iOS 27.0.1 / `24A446`, the downloaded IM4P file is:

   ```text
   kernelcache.iphone18,3-24A446.im4p
   23,390,449 bytes (~22.3 MiB)
   ```

   It comes from an approximately 11.9 GiB IPSW, but the app **does not download the entire IPSW**.
4. After the download, the app validates the file size and SHA-256 before running KASLR disclosure.
5. The result is cached in the app container at:

   ```text
   Library/Caches/Kernelcaches/kernelcache.iphone18,3-24A446.im4p
   ```

   Later runs use `KASLR KERNELCACHE cache HIT` and do not download it again. Uninstalling the app or clearing its container causes a fresh download.

If online firmware metadata lookup or the CDN download fails, or if the downloaded file fails validation, `krw.m` retries with fallback parameters hardcoded in the target profile: the Apple CDN IPSW URL, board, and optional size/SHA-256 fields (all populated for iPhone 18,3). The fallback does not contain Apple firmware itself; it only provides the download location and verification data.

Chiikawa displays the following while downloading:

```text
downloading kernelcache...
Downloading the required kernelcache.
Keep the app open.
```

Once the download finishes and KASLR disclosure starts, the title returns to `defeating kASLR...`. The root Terminus app reports download status in its log output and does not have a dedicated SwiftUI download prompt.

## 10. Troubleshooting

### `failed — reboot and try again`

Do a full reboot and retry. Also check:

- Whether the device model and OS build are in the supported list;
- Whether the network can reach `updates.cdn-apple.com` (and `api.appledb.dev` for online lookup);
- Whether the first download completed and passed SHA-256 validation.

### The UI stays on `do it`

Without `--auto-run`, the app waits for a button press. Tap it manually or launch with `--auto-run`.

### Respring during RemoteCall

RemoteCall continuously occupies SpringBoard's main thread. On a freshly rebooted or busy device, the SpringBoard watchdog may terminate it and cause a respring. Reboot fully, let the system settle, and retry; after a respring, also do a full reboot before retrying.

### Removing installed apps

Reinstalling creates a fresh app container, so the first-run kernelcache download will happen again.
