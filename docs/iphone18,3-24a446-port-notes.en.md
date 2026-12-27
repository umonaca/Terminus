# iPhone 17 (iPhone18,3) / iOS 27.0.1 (24A446) Port Notes

This document records the reasoning, implementation, validation, and pitfalls
from adapting Terminus and its RemoteCall Demo to the iPhone 17 (`iPhone18,3`,
V57AP, iOS 27.0.1 build `24A446`) while keeping the existing macOS / Xcode 26
host.

---

## 1. Scope and Result

The work covered three layers:

1. **Terminus kernel primitive**: add an exact-build target profile for
   `iPhone18,3` / `24A446`, validate KASLR recovery, kernel read/write, and the
   API proof on the connected device.
2. **RemoteCall Demo**: add `iPhone18,3` / `24A446` to the exact arm64e.x1
   RemoteCall targets, including the V57AP-specific `struct thread` offset
   corrections, and verify that SpringBoard receives the animated overlay.
3. **Local customization**: add a separate `Chiikawa` app target using a custom
   overlay image and app icon, without overwriting the existing `Demo` app on
   the device.

On-device results:

- Terminus: `KASLR PASS slide=0x386f0000`, kernel base
  `0xfffffe003f6fc000`, `KRW PROOF PASS total_ms=126232`, and
  `KRW_API PROBE PASS` with `capabilities=0xbff`.
- Demo RemoteCall: `RC DUO CALL overlay=PASS ... restore=outer-run-loop` and
  `RC DUO PASS function=remote-call pid=37 ... replaceable_same_boot=1`.
- Chiikawa variant: built, installed alongside Demo (different bundle ID), and
  verified with the same `overlay=PASS` result and a Home Screen screenshot.

---

## 2. Environment and Device Facts

| Item | Value |
| --- | --- |
| Device | iPhone 17, `ProductType=iPhone18,3`, board `V57AP` |
| OS | iOS 27.0.1, build `24A446` |
| Kernel UUID | `A5A62616-FA9C-337E-9C97-41BB2D427C63` |
| Kernelcache IM4P SHA-256 | `594bb83a240f165b2f7494e442287c4957ac60b45034588cbffaf8bc7b88ae8f` |
| Raw kernelcache SHA-256 | `349c4692a6a85df0d396681f28d2d48dc04b95c6d60df0f94d84501e3d0c57e3` |
| Static kernel base | `0xfffffe000700c000` |
| Text-exec base | `0xfffffe000ab44000` |
| ANE interface | `AppleH16ANEInterface`, HWX CPU subtype `10` |
| Host toolchain | Xcode 26.3, iPhoneOS 26.2 SDK, macOS 15.x (Darwin 24.6) |
| Signing | Team `7U98AG2JMJ`, wildcard provisioning profile, `ARCHS=arm64e` |
| Demo bundle ID | `com.forcequit.demo` |
| Chiikawa bundle ID | `moe.jabberwocky.chiikawa` |

The exact-build raw kernelcache was used for every address and offset
derivation; the exact IM4P kernelcache was pushed into the app container cache
so the on-device test did not depend on a live firmware download.

---

## 3. Workflow and Design

1. **Establish an exact baseline.** Use the exact 24A446 kernelcache (raw and
   IM4P) and verify its hash before deriving anything. The previous
   FilzaJailed27 run on the same device confirmed that the device is
   susceptible and provided a KPF-derived ground truth for the profile.
2. **Add the Terminus target profile.** Fill in `sources/krw/target_profile.m`
   and `device_profiles/iphone18,3-24a446.json` with exact addresses, scratch
   geometry, ANE template metadata, planes, and capability flags.
3. **Make the build work on the existing host.** Xcode 26.3 ships the iOS 26.2
   SDK, whose `vm_statistics64_data_t` is 40 words (160 bytes), whereas the
   iOS 27 kernel ABI uses 68 words (`0x1a0` bytes). Add a guarded compatibility
   shim only when `__IPHONE_OS_VERSION_MAX_ALLOWED < 270000`.
4. **Validate Terminus on hardware.** Build with team signing, push the exact
   kernelcache into the container, and run `--auto` / proof tests.
5. **Derive RemoteCall offsets from the exact 18,3 kernel.** Start from the
   existing 19,4 / 24A94425 x1 layout, confirm which 24A446 shared fields are
   unchanged, derive the 18,3-only globals, and inspect the 18,3 `struct
   thread` layout for differences.
6. **Validate the overlay end to end.** Launch Demo with `--auto-run`, inspect
   worker I/O sequence logs, verify `overlay=PASS`, confirm `RC DUO PASS`, and
   take a screenshot of the Home Screen.
7. **Add the custom app as an isolated target.** Create a `Chiikawa` target
   with a distinct bundle ID, Info.plist, asset catalog, and overlay resource
   so the existing Demo app remains installed and untouched.

---

## 4. Core Terminus Profile

The iPhone18,3 / 24A446 profile uses:

- `staticKernelBase = 0xfffffe000700c000`, `imageSize = 0x49b8000`
- `traceRingBase = 0xfffffe000b980ee0`, `traceRingCounter = 0xfffffe000b998ee0`
- `scratchBase = 0xfffffe000b995ee0`, `scratchSize = 0x3000`
- `textExecBase = 0xfffffe000ab44000`, `textExecProbeSize = 0x100000`
- `hostVMInfo64ControlBase = 0xfffffe000b714128`,
  `hostVMInfo64DataBase = 0xfffffe000b815030`, `hostVMInfo64Size = 0x1a0`
- Bulk read control `0xfffffe000b714218`, data `0xfffffe000b8152cc`,
  flavor 3 / count 4; bulk read ack control `0xfffffe000b714150`,
  data `0xfffffe000b8151d0`, flavor 5 / count 12
- `readPostObjectLinkOffset = 0x2710`, read sink planes 237/238,
  write planes 93/94, `hwxCPUSubtype = 10`, `zeroMapCount = 2`
- `read_template`, `write_max_template`, `write_exact6_template`,
  `zero_h18_template`

Two `sources/krw/krw.m` changes were needed:

1. **Older SDK compatibility**: when built against the iOS 26.2 SDK,
   redefine `HOST_VM_INFO64_COUNT` to `0x68` and mirror the 68-word
   `vm_statistics64_data_t` layout using an opaque-word struct. This block is
   preprocessed out by Xcode 27 / iOS 27 SDK.
2. **Template subtype admission**: `zero_h18_template` carries source subtype
   `11`, while the 18,3 profile's `hwxCPUSubtype` is `10`. The original check
   accepted only source subtype 7 or the running profile subtype. Since the
   template is retargeted to the actual ANE subtype, accept the known retarget
   sources (3, 7, 11) as well as the native profile subtype.

Validation log:

- `KASLR PASS slide=0x386f0000`
- `KRW PROOF PASS total_ms=126232`
- `KRW_API PROBE PASS` with `capabilities=0xbff`
- Profile file is marked `runtime_validated: true`.

---

## 5. RemoteCall Demo Adaptation

### 5.1 Target selection and global overrides

The existing arm64e.x1 RemoteCall table starts from iPhone19,4 / 24A94425.
For 24A446, the iPhone19,2 target overrides the late `__DATA` globals. The new
iPhone19,2 / 24A446 and iPhone18,3 / 24A446 targets are kept separate so an
unknown tuple can never silently fall through.

For iPhone18,3 / 24A446:

| Global | Value |
| --- | --- |
| `allproc` | `0xfffffe000b79c840` |
| `pid_hash_descriptor` | `0xfffffe000b853618` |
| `platform_task_policy` | `0xfffffe0007ea1600` |

The globals were derived from the exact 18,3 kernelcache:

- `allproc`: matched the proc hash insert path at `0xfffffe000b0a6290`.
- `pid_hash_descriptor`: loaded at `0xfffffe000b0f29bc`; lookup uses
  `link - 0xa0` and reads `p_pid` at `proc + 0x60`.
- `platform_task_policy`: `convert_port_to_task` gate at `0xfffffe000abc9394`,
  matching iPhone19,2's gate at `0xfffffe000ac00838`.

### 5.2 V57AP `struct thread` is 8 bytes smaller

The critical discovery was that the 18,3 `struct thread` tail starts 8 bytes
earlier than the 19,2 layout. Early fields through `thread_jop_pid` are
unchanged, and the embedded `thread_ro` layout itself is unchanged, but the
following fields shift by `-8`:

| Field | 24A94425 / 19,2 | iPhone18,3 / 24A446 |
| --- | --- | --- |
| `thread_mach_exc_os_reason` | `0x3c8` | `0x3c0` |
| `thread_mach_exc_type` | `0x3cc` | `0x3c4` |
| `thread_mach_exc_code` | `0x3d0` | `0x3c8` |
| `thread_mach_exc_subcode` | `0x3d8` | `0x3d0` |
| `thread_task_threads` | `0x418` | `0x410` |
| `thread_t_tro` | `0x428` | `0x420` |
| `thread_ipc_active` | `0x443` | `0x43b` |
| `thread_ast` | `0x444` | `0x43c` |
| `thread_mutex_lck_mtx_data` | `0x450` | `0x448` |
| `thread_control_port` | `0x460` | `0x458` |
| `thread_ctid` | `0x500` | `0x4f8` |
| `thread_size` | `0x5e8` | `0x5e0` |
| `thread_zone_element_size` | `0x7e8` | `0x7e0` |

Representative 18,3 verification sites:

- `thread_options = 0xc8`: `0xfffffe000ac26a14` (`ldrsh [x19,#0xc8]`, tested
  with `tbz #0x1f` for `TH_IN_MACH_EXCEPTION = 0x8000`).
- `thread_task_threads = 0x410`: insertion at `0xfffffe000ac22340`
  (`add x9,x10,#0x410`).
- `thread_t_tro = 0x420`: `get_thread_ro` around
  `0xfffffe000ac4b05c..068`.
- `thread_ctid = 0x4f8`: 5,298 TPIDR_EL1-based 32-bit accesses in 18,3
  correspond to 5,396 accesses at `0x500` in 19,2; also written at
  `0xfffffe000b42bdbc`.
- `thread_size = 0x5e0`: `thread_create` at `0xfffffe000ac21c14`.
- `thread_zone_element_size = 0x7e0`: threads zone init at
  `0xfffffe000b42bde4`.
- `proc_sigacts = 0x190` unchanged: sigaction function at
  `0xfffffe000b1050a4` computes `x0 + 0x190` and uses the same `sigacts`
  offsets (`0x390`, `0x410`, `0x414`, `0x41c`, `0x420`, `0x444`) as 19,2.
- `proc`, `task`, `pmap`, `ipc`, `uthread`, and `thread_ro` fields were
  checked and remain unchanged.

### 5.3 Failure and root cause

The first device run failed in the read-only snapshot before any
kernel/TRO-modifying writes:

```text
RC DUO FAIL error=thread_ro task contained invalid pointer 0x0000010e0000057e
```

Worker I/O sequence 919–929 showed the wrong 19,2 offsets in action:

- seq 919–924: self task/itk space, ipc chain, `proc_name`, and
  `task_threads` all succeeded.
- seq 925: read `targetThread + 0x428` (wrong; true `t_tro` is `0x420`) and
  got fake `thread_ro = 0xfffffe101c004a00`.
- seq 926: read `targetThread + 0x420` as predecessor (wrong; true is
  `thread_task_threads + 8 = 0x418`).
- seq 927: read `targetThread + 0x500` as ctid (wrong; true is `0x4f8`).
- seq 928: fake `thread_ro + 0` passed the owner check.
- seq 929: fake `thread_ro + 0x28` returned `0x0000010e0000057e`, producing
  the invalid-pointer error.

Root cause: applying the iPhone19,2 shared-layout assumption to iPhone18,3
without overriding the V57AP `struct thread` tail offsets. After adding the
overrides in `demo/app/remotecall/offsets_24a94425.h`, the snapshot and the
full RemoteCall path succeeded.

### 5.4 Validation

Successful Demo log:

```text
RC DUO CALL overlay=PASS window=0x06000075487cd000 image_view=0x0d0000755543af80 restore=outer-run-loop
RC DUO PASS function=remote-call pid=37 thread=0xf5fffe28e371c100 restore=state,fields,task-guard handler=retained replaceable_same_boot=1
RC DUO CLEANUP target_handler_retained=1 reason=threads-ro-rotated reboot_required=1
```

No `Documents/bulk_session.open` remained in the Demo container. The retained
exception handler after the TRO rotation means a clean re-run should be done
after a full reboot; respring is not sufficient because it does not reset
kernel-side state.

---

## 6. Local Chiikawa App Variant

The custom app was implemented as a separate Xcode target named `Chiikawa`
rather than modifying the installed Demo:

- Bundle ID: `moe.jabberwocky.chiikawa`
- Display name: `Chiikawa`
- Executable/product name: `Chiikawa`
- Resources: `demo/app/chiikawa/`
  - `Info.plist` with `CFBundleDisplayName = Chiikawa`
  - `Assets.xcassets/AppIcon.appiconset/appicon-1024.png` (1024×1024 opaque
    PNG; iOS applies the icon mask)
  - `revealer_squircle.png` (200×200 RGBA PNG)
- Build settings copy the Demo target and reuse the same source files, but
  use the Chiikawa Info.plist and asset catalog.
- `content_view.swift` uses `CFBundleDisplayName` for its navigation title so
  Demo still shows "Demo" and Chiikawa shows "Chiikawa".

The source image `/Users/sakura/Pictures/chiikawa2026.image` was actually a
300×300 baseline JPEG (JFIF 1.01, RGB, no alpha) despite its extension. It was
resized to 200×200 and round-clipped by reusing the alpha mask of the original
`revealer_squircle.png`, producing the same squircle-like corner shape without
changing its opaque background. The result is
`~/Projects/Terminus-work/chiikawa200-rounded.png`. The app icon was generated
at 1024×1024 as an opaque RGB PNG (app icons must not contain alpha).

Validation: installed with a different bundle ID from Demo, launched with
`--auto-run`, and observed:

```text
RC DUO CALL overlay=PASS window=0x0200007d4b2cc800 image_view=0x0e00007d4bafd900 restore=outer-run-loop
RC DUO PASS function=remote-call pid=37 thread=0xf1fffe2311de7040 restore=state,fields,task-guard handler=retained replaceable_same_boot=1
```

A Home Screen screenshot confirmed both the original Demo and Chiikawa icons
were present, and the animated Chiikawa overlay was running.

---

## 7. Pitfalls and Fixes

### 7.1 `struct thread` tail offset mismatch

The biggest trap was assuming iPhone19,2 and iPhone18,3 shared the exact
structure layout because both are 24A446. The V57AP 18,3 kernel has an
8-byte-smaller thread tail. The failure surfaced as a misleading invalid
pointer during a read-only snapshot. Verify structure offsets per exact
machine kernel, not per OS build alone.

### 7.2 Xcode 26 SDK vs iOS 27 ABI

The installed Xcode 26.3 / iOS 26.2 SDK defines `vm_statistics64_data_t` as
40 words (160 bytes), while the iOS 27 kernel uses 68 words (`0x1a0` bytes)
and `HOST_VM_INFO64_COUNT = 0x68`. A `_Static_assert` in
`sources/krw/krw.m` catches the mismatch. The local fix is a guarded
preprocessor shim that is inert under an iOS 27 SDK; it should be excluded
from a clean upstream patch.

### 7.3 Template subtype admission

`zero_h18_template` has source subtype 11, but the 18,3 ANE profile advertises
subtype 10. The original validation accepted only 7 or the target subtype, so
template loading failed before the exploit ran. Allow the known retargetable
source subtypes (3, 7, 11) and retain the retargeting write to the actual
profile subtype.

### 7.4 Kernelcache download, cache path, and fallback

On the first launch the app tried to download the kernelcache and stalled. The
initial workaround was to push the exact
`kernelcache.iphone18,3-24A446.im4p` into
`Library/Caches/Kernelcaches/kernelcache.iphone18,3-24A446.im4p` before
launching. Pushing a local directory named `Kernelcaches` into an already
named remote `Library/Caches/Kernelcaches` created a nested
`Kernelcaches/Kernelcaches` directory and still caused a cache miss; push the
file directly after the parent directory exists.

Later investigation showed that CDN edges and networks differ in Range
handling: some edges omit the optional `Accept-Ranges` header on HEAD while
still serving valid 206 responses to a Range GET.
`third_party/partial/src/partial.m` previously treated a missing header as no
Range support. It now rejects only an explicit non-`bytes` declaration, while
`_getBytesInRange` continues to verify that every response is 206 Partial
Content.

Target profiles also record exact-build download metadata: `board`,
`firmwareURL`, `kernelcacheSize`, and `kernelcacheSHA256`. If online firmware
metadata lookup fails or the downloaded image is invalid, the app retries with
the profile `firmwareURL` through `libgrabkernel2`'s
`grab_kernelcache_from_url`, and accepts the file only after validating its
size and IM4P SHA-256. Known parameters are currently recorded for
`iphone18,3-24A446` (23,390,449 bytes, SHA-256 `594bb83a...`) and
`iphone19,2-24A446`; both the primary online lookup and fallback paths have
been verified on device.

### 7.5 Static-analysis tooling traps

- `disasm_range.py` takes a **length**, not an end VA. Passing an end address
  generated a huge disassembly and left misleading empty-looking results.
- The script defaults to the 18,3 raw kernelcache; set `KC_RAW` to the 19,2
  raw kernelcache when comparing the reference build.
- Hand-written little-endian instruction bytes were occasionally wrong; verify
  by decoding words via Python/objdump rather than guessing.
- `get_thread_ro` starts at `pacibsp`; the first `ldr` inside the function is
  not the function start. Use nearby callers and exact disassembly.
- Cross-checking field offsets with bulk patterns worked well: TPIDR_EL1
  accesses at `0x500` in 19,2 matched `0x4f8` in 18,3 with the same instruction
  shapes.

### 7.6 Reboot vs respring

Respring only restarts the SpringBoard user-space process. It does not clear
kernel-side state such as ANE/transport state, TRO rotations, retained
exception handlers, or the `bulk_session.open` boot-time marker. After a
successful run the log still reports
`target_handler_retained=1 reason=threads-ro-rotated reboot_required=1`; use
a full reboot before a clean retry.

### 7.7 Demo launch needs `--auto-run`

Without `--auto-run` the SwiftUI app waits on the initial "do it" button and
appears stuck. Launch with:
`xcrun devicectl device process launch --console --terminate-existing
--device <uuid> com.forcequit.demo --auto-run`.

### 7.8 Separate install and icon rules

To preserve the installed Demo, install the variant with a different bundle
ID (`moe.jabberwocky.chiikawa`). App icons must be opaque RGB; the overlay PNG
is intentionally RGBA with transparent rounded corners, using the original
mask so its shape matches the existing `{R}` icon. A JPEG with a `.image`
extension still needs format-aware conversion; the 300×300 source was resized
to 200×200 and given a 1024×1024 opaque app-icon companion.

### 7.9 Process and task hygiene

Old app processes and background helper jobs can remain after a test session.
The old Terminus process was harmless (Demo completed normally), but leftover
background scripts (for example an old kernel byte scan) should be terminated
during cleanup. A full phone reboot clears the retained kernel state left by
a successful RemoteCall run.

---

## 8. Upstream Patch Guidance

For a clean upstream submission, split the work into reviewable pieces:

1. **Core target support**: `sources/krw/target_profile.m`,
   `device_profiles/iphone18,3-24a446.json`, `readme.md`,
   `tests/audit_static.py`, and the template subtype admission fix in
   `sources/krw/krw.m`.
2. **Demo RemoteCall support**: `demo/app/demo_target.*`,
   `demo/app/demo_run.m`, `demo/app/remotecall/duo_milestone.m`,
   `demo/app/remotecall/offsets_24a94425.h`, and
   `demo/tests/audit_static.py`.

Do **not** include local-only pieces in the upstream patch:

- the `__IPHONE_OS_VERSION_MAX_ALLOWED < 270000` `vm_statistics64_data_t`
  shim (environment compatibility, inert under Xcode 27 / iOS 27 SDK; keep it
  in a local branch or separate compatibility commit if needed);
- the `NSLog` added in `src/main.m` for console capture;
- the Chiikawa target, `demo/app/chiikawa/`, app icons, and the dynamic app
  title change in `content_view.swift`;
- local signing team, derived data, and `~/Projects/Terminus-work` paths.

Upstream code contains `_Static_assert(sizeof(vm_statistics64_data_t) ==
0x1a0, ...)` and assumes the iOS 27 SDK layout. Building a clean upstream
patch without the shim therefore requires Xcode 27 (iOS 27 SDK) and its
supported newer macOS, or relying on upstream CI for that compile check. The
host used here is Xcode 26.3 on macOS 15.x / Darwin 24.6, which is not expected
to officially run Xcode 27; options are upgrading macOS, using another Mac or
VM, or keeping the guarded shim locally for on-device testing while submitting
the clean patch upstream.

---

## 9. Reproducibility and Artefacts

Repository commits on branch `feat/iphone18,3-24a446`:

- `4574a14` — Add iPhone18,3 24A446 target profile
- `bec4965` — Add iPhone18,3 24A446 RemoteCall Demo target
- `6c19dee` — Add Chiikawa app variant with custom icon and overlay

Key local artefacts outside the repository (in `~/Projects/Terminus-work`):

- `device-data/iphone18,3-24A446/kernelcache.iphone18,3-24A446.im4p` and
  `.raw` (exact build kernelcache and raw analysis copy)
- `device-data/iphone18,3-24A446/derived-profile.txt` (KPF-derived profile)
- `tools/disasm_range.py`, `tools/xref_finder.py`, `tools/find_bytes.py`
- `tools/kpf_dump/` (KPF parser driver)
- `build-demo.log`, `demo-run-console.log`, `demo-run-console2.log`
- `build-chiikawa.log`, `chiikawa-run-console2.log`
- `overlay-success.png`, `chiikawa-overlay-success.png`,
  `chiikawa-installed.png`
- `chiikawa200-rounded.png` (final rounded overlay image)
- `README.md` (local run notes)

Typical build and launch commands:

```sh
xcodebuild -project demo/Demo.xcodeproj -scheme Demo \
  -configuration Debug -destination generic/platform=iOS \
  -derivedDataPath ~/Projects/Terminus-work/build-demo \
  DEVELOPMENT_TEAM=7U98AG2JMJ build

xcodebuild -project demo/Demo.xcodeproj -scheme Chiikawa \
  -configuration Debug -destination generic/platform=iOS \
  -derivedDataPath ~/Projects/Terminus-work/build-chiikawa \
  DEVELOPMENT_TEAM=7U98AG2JMJ build

xcrun devicectl device process launch --console --terminate-existing \
  --device <device-uuid> com.forcequit.demo --auto-run
```
