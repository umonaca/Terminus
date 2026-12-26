# iPhone 17 (iPhone18,3) / iOS 27.0.1 (24A446) Port Notes
# iPhone 17（iPhone18,3）/ iOS 27.0.1（24A446）适配记录

This document records the reasoning, implementation, validation, and pitfalls
from adapting Terminus and its RemoteCall Demo to the iPhone 17 (`iPhone18,3`,
V57AP, iOS 27.0.1 build `24A446`) while keeping the existing macOS / Xcode 26
host. It is written in both English and Chinese.

本文记录了在保留现有 macOS / Xcode 26 构建环境的前提下，将 Terminus 及其
RemoteCall Demo 适配到 iPhone 17（`iPhone18,3`，V57AP，iOS 27.0.1 build
`24A446`）时的思路、实现、验证过程和踩过的坑。文档采用中英文双语撰写。

---

## 1. Scope and Result / 范围与结果

### English

The work covered two layers:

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

### 中文

本次工作分为三个层次：

1. **Terminus 内核原语**：为 `iPhone18,3` / `24A446` 添加精确 build 的
   target profile，并在真机上验证 KASLR 恢复、内核读写和 API proof。
2. **RemoteCall Demo**：将 `iPhone18,3` / `24A446` 加入 exact arm64e.x1
   RemoteCall 目标，修正 V57AP 特有的 `struct thread` 偏移，并验证
   SpringBoard 成功安装动画悬浮层。
3. **本地定制**：新增独立的 `Chiikawa` App target，使用自定义悬浮图片和
   App 图标，同时不覆盖设备上已有的 `Demo` App。

真机结果：

- Terminus：`KASLR PASS slide=0x386f0000`，内核基址
  `0xfffffe003f6fc000`，`KRW PROOF PASS total_ms=126232`，
  `KRW_API PROBE PASS`，`capabilities=0xbff`。
- Demo RemoteCall：`RC DUO CALL overlay=PASS ... restore=outer-run-loop`，
  `RC DUO PASS function=remote-call pid=37 ... replaceable_same_boot=1`。
- Chiikawa 变体：成功构建、以独立 bundle ID 安装（没有覆盖 Demo），并通过
  同样的 `overlay=PASS` 结果和主屏截图验证。

---

## 2. Environment and Device Facts / 环境与设备事实

| Item / 项目 | Value / 值 |
| --- | --- |
| Device / 设备 | iPhone 17, `ProductType=iPhone18,3`, board `V57AP` |
| OS / 系统 | iOS 27.0.1, build `24A446` |
| Kernel UUID | `A5A62616-FA9C-337E-9C97-41BB2D427C63` |
| Kernelcache IM4P SHA-256 | `594bb83a240f165b2f7494e442287c4957ac60b45034588cbffaf8bc7b88ae8f` |
| Raw kernelcache SHA-256 | `349c4692a6a85df0d396681f28d2d48dc04b95c6d60df0f94d84501e3d0c57e3` |
| Static kernel base / 静态内核基址 | `0xfffffe000700c000` |
| Text-exec base / Text-exec 基址 | `0xfffffe000ab44000` |
| ANE interface | `AppleH16ANEInterface`, HWX CPU subtype `10` |
| Host toolchain / 主机工具链 | Xcode 26.3, iPhoneOS 26.2 SDK, macOS 15.x (Darwin 24.6) |
| Signing / 签名 | Team `7U98AG2JMJ`, wildcard provisioning profile, `ARCHS=arm64e` |
| Demo bundle ID | `com.forcequit.demo` |
| Chiikawa bundle ID | `com.forcequit.chiikawa` |

The exact-build raw kernelcache was used for every address and offset
derivation; the exact IM4P kernelcache was pushed into the app container cache
so the on-device test did not depend on a live firmware download.

所有地址和偏移都从该精确 build 的 raw kernelcache 推导；精确的 IM4P
kernelcache 被预先推入 App 容器缓存，避免真机测试依赖在线固件下载。

---

## 3. Workflow and Design / 工作思路

### English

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

### 中文

1. **建立精确基线**：先确认 24A446 的精确 raw / IM4P kernelcache 及其
   SHA-256；此前 FilzaJailed27 在同一设备上的成功运行验证了漏洞适用性，
   并提供了 profile 的 KPF 基线数据。
2. **添加 Terminus target profile**：在 `sources/krw/target_profile.m`
   和 `device_profiles/iphone18,3-24a446.json` 中填写精确地址、scratch
   布局、ANE 模板元数据、plane 编号和能力位。
3. **让现有主机完成编译**：Xcode 26.3 自带 iOS 26.2 SDK，其
   `vm_statistics64_data_t` 为 40 words（160 字节），而 iOS 27 内核 ABI
   为 68 words（`0x1a0` 字节）。仅在
   `__IPHONE_OS_VERSION_MAX_ALLOWED < 270000` 时启用带条件的兼容 shim。
4. **真机验证 Terminus**：使用 team 签名构建，将精确 kernelcache 推入
   App 容器，然后运行 `--auto` / proof 测试。
5. **推导 RemoteCall 偏移**：从已有的 19,4 / 24A94425 x1 布局出发，确认
   24A446 共享字段中哪些没有变化，推导 18,3 的全局变量，并检查 18,3
   `struct thread` 的结构差异。
6. **端到端验证悬浮层**：带 `--auto-run` 启动 Demo，检查 worker I/O
   序列日志，确认 `overlay=PASS`、`RC DUO PASS`，并截取主屏截图。
7. **将自定义 App 隔离为独立 target**：创建独立 bundle ID、Info.plist、
   Asset Catalog 和悬浮图片的 `Chiikawa` target，从而不覆盖原有 Demo。

---

## 4. Core Terminus Profile / 核心 Terminus Profile

### English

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

### 中文

iPhone18,3 / 24A446 profile 使用：

- `staticKernelBase = 0xfffffe000700c000`，`imageSize = 0x49b8000`
- `traceRingBase = 0xfffffe000b980ee0`，`traceRingCounter = 0xfffffe000b998ee0`
- `scratchBase = 0xfffffe000b995ee0`，`scratchSize = 0x3000`
- `textExecBase = 0xfffffe000ab44000`，`textExecProbeSize = 0x100000`
- `hostVMInfo64ControlBase = 0xfffffe000b714128`，
  `hostVMInfo64DataBase = 0xfffffe000b815030`，`hostVMInfo64Size = 0x1a0`
- bulk read：control `0xfffffe000b714218`，data `0xfffffe000b8152cc`，
  flavor 3 / count 4；bulk read ack：control `0xfffffe000b714150`，
  data `0xfffffe000b8151d0`，flavor 5 / count 12
- `readPostObjectLinkOffset = 0x2710`，读 sink planes 237/238，
  写 planes 93/94，`hwxCPUSubtype = 10`，`zeroMapCount = 2`
- 模板：`read_template`、`write_max_template`、`write_exact6_template`、
  `zero_h18_template`

`sources/krw/krw.m` 中有两处必要改动：

1. **旧 SDK 兼容**：用 iOS 26.2 SDK 编译时，将 `HOST_VM_INFO64_COUNT`
   重定义为 `0x68`，并用不透明 word 结构镜像 68 words 的
   `vm_statistics64_data_t` 布局。该块在 Xcode 27 / iOS 27 SDK 下会被
   预处理器完全排除。
2. **模板 subtype 准入**：`zero_h18_template` 头部的 source subtype 为
   `11`，而 18,3 profile 的 `hwxCPUSubtype` 是 `10`。原逻辑只接受 source
   subtype 7 或当前 profile subtype，因此会拒绝该模板。由于模板会被
   retarget 到实际 ANE subtype，允许已知的 source subtype（3、7、11）
   以及当前 profile 的原生 subtype。

验证日志：

- `KASLR PASS slide=0x386f0000`
- `KRW PROOF PASS total_ms=126232`
- `KRW_API PROBE PASS`，`capabilities=0xbff`
- profile 文件标记 `runtime_validated: true`。

---

## 5. RemoteCall Demo Adaptation / RemoteCall Demo 适配

### English

#### 5.1 Target selection and global overrides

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

#### 5.2 V57AP `struct thread` is 8 bytes smaller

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

#### 5.3 Failure and root cause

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

#### 5.4 Validation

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

### 中文

#### 5.1 目标选择和全局变量覆盖

已有的 arm64e.x1 RemoteCall 表以 iPhone19,4 / 24A94425 为基准；24A446 的
iPhone19,2 目标覆盖了后段 `__DATA` 全局变量。新的 iPhone19,2 / 24A446 与
iPhone18,3 / 24A446 目标分开保存，确保未知设备组合不会静默沿用。

iPhone18,3 / 24A446 的全局变量：

| 全局变量 | 值 |
| --- | --- |
| `allproc` | `0xfffffe000b79c840` |
| `pid_hash_descriptor` | `0xfffffe000b853618` |
| `platform_task_policy` | `0xfffffe0007ea1600` |

推导依据（均来自精确 18,3 kernelcache）：

- `allproc`：与 `0xfffffe000b0a6290` 的 proc hash 插入路径匹配。
- `pid_hash_descriptor`：在 `0xfffffe000b0f29bc` 加载；查找使用
  `link - 0xa0`，并在 `proc + 0x60` 读取 `p_pid`。
- `platform_task_policy`：`convert_port_to_task` 门控位于
  `0xfffffe000abc9394`，与 iPhone19,2 的 `0xfffffe000ac00838` 指令序列
  一致。

#### 5.2 V57AP 的 `struct thread` 小了 8 字节

关键发现是：18,3 的 `struct thread` 尾部比 19,2 布局提前 8 字节。
`thread_jop_pid` 之前的早期字段没变，嵌入的 `thread_ro` 自身布局也没变，
但以下字段整体 `-8`：

| 字段 | 24A94425 / 19,2 | iPhone18,3 / 24A446 |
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

18,3 上的代表性验证点：

- `thread_options = 0xc8`：`0xfffffe000ac26a14`（`ldrsh [x19,#0xc8]`，
  随后用 `tbz #0x1f` 检查 `TH_IN_MACH_EXCEPTION = 0x8000`）。
- `thread_task_threads = 0x410`：`0xfffffe000ac22340`
  （`add x9,x10,#0x410`）。
- `thread_t_tro = 0x420`：`get_thread_ro` 位于
  `0xfffffe000ac4b05c..068` 附近。
- `thread_ctid = 0x4f8`：18,3 中 5,298 个基于 TPIDR_EL1 的 32 位访问对应
  19,2 中 5,396 个 `0x500` 访问；同时可见于
  `0xfffffe000b42bdbc` 的写入。
- `thread_size = 0x5e0`：`thread_create` 位于
  `0xfffffe000ac21c14`。
- `thread_zone_element_size = 0x7e0`：threads zone 初始化位于
  `0xfffffe000b42bde4`。
- `proc_sigacts = 0x190` 未变：`0xfffffe000b1050a4` 处的 sigaction 函数
  计算 `x0 + 0x190`，并使用与 19,2 相同的 `sigacts` 偏移（`0x390`、
  `0x410`、`0x414`、`0x41c`、`0x420`、`0x444`）。
- `proc`、`task`、`pmap`、`ipc`、`uthread` 和 `thread_ro` 字段均已检查，
  保持不变。

#### 5.3 失败现象和根因

第一次真机运行在只读快照阶段就失败了，尚未进行任何修改内核/TRO 的写入：

```text
RC DUO FAIL error=thread_ro task contained invalid pointer 0x0000010e0000057e
```

Worker I/O 序列 919–929 清楚显示了误用 19,2 偏移的过程：

- seq 919–924：self task/itk space、ipc 链、`proc_name`、`task_threads`
  都成功。
- seq 925：读取 `targetThread + 0x428`（错误；正确的 `t_tro` 是 `0x420`），
  得到伪造的 `thread_ro = 0xfffffe101c004a00`。
- seq 926：读取 `targetThread + 0x420` 作为前驱（错误；正确是
  `thread_task_threads + 8 = 0x418`）。
- seq 927：读取 `targetThread + 0x500` 作为 ctid（错误；正确是 `0x4f8`）。
- seq 928：伪造 `thread_ro + 0` 通过了 owner 检查。
- seq 929：伪造 `thread_ro + 0x28` 返回 `0x0000010e0000057e`，触发
  invalid pointer 错误。

根因：把 19,2 与 18,3 共享结构布局的假设沿用到 18,3，却没有覆盖 V57AP
`struct thread` 尾部偏移。在 `demo/app/remotecall/offsets_24a94425.h`
中加入覆盖之后，快照和完整 RemoteCall 流程均成功。

#### 5.4 验证结果

Demo 成功日志：

```text
RC DUO CALL overlay=PASS window=0x06000075487cd000 image_view=0x0d0000755543af80 restore=outer-run-loop
RC DUO PASS function=remote-call pid=37 thread=0xf5fffe28e371c100 restore=state,fields,task-guard handler=retained replaceable_same_boot=1
RC DUO CLEANUP target_handler_retained=1 reason=threads-ro-rotated reboot_required=1
```

Demo 容器中没有残留 `Documents/bulk_session.open`。TRO 轮换后保留的异常
处理端口意味着干净重跑前需要完整重启；respring 不够，因为它不会重置内核
侧状态。

---

## 6. Local Chiikawa App Variant / 本地 Chiikawa App 变体

### English

The custom app was implemented as a separate Xcode target named `Chiikawa`
rather than modifying the installed Demo:

- Bundle ID: `com.forcequit.chiikawa`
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

### 中文

自定义 App 以独立的 `Chiikawa` Xcode target 实现，而不是修改已安装的 Demo：

- Bundle ID：`com.forcequit.chiikawa`
- 显示名称：`Chiikawa`
- 可执行文件/product 名称：`Chiikawa`
- 资源目录：`demo/app/chiikawa/`
  - `Info.plist`：`CFBundleDisplayName = Chiikawa`
  - `Assets.xcassets/AppIcon.appiconset/appicon-1024.png`（1024×1024
    不透明 PNG；圆角由 iOS 自动应用）
  - `revealer_squircle.png`（200×200 RGBA PNG）
- 构建配置复制 Demo target 的源文件列表，但使用 Chiikawa 的 Info.plist 和
  Asset Catalog。
- `content_view.swift` 的导航标题改为读取 `CFBundleDisplayName`，因此 Demo
  仍显示 Demo，Chiikawa 显示 Chiikawa。

源文件 `/Users/sakura/Pictures/chiikawa2026.image` 虽然后缀是 `.image`，实际
是 300×300 的 baseline JPEG（JFIF 1.01，RGB，无 alpha）。将它缩到 200×200，
并复用原 `revealer_squircle.png` 的 alpha 蒙版做圆角裁剪，保持原图不透明
背景不变，结果是 `~/Projects/Terminus-work/chiikawa200-rounded.png`。
App 图标另存为 1024×1024 不透明 RGB PNG（App 图标不能带 alpha）。

验证：用不同 bundle ID 安装（不覆盖 Demo），带 `--auto-run` 启动后观察到：

```text
RC DUO CALL overlay=PASS window=0x0200007d4b2cc800 image_view=0x0e00007d4bafd900 restore=outer-run-loop
RC DUO PASS function=remote-call pid=37 thread=0xf1fffe2311de7040 restore=state,fields,task-guard handler=retained replaceable_same_boot=1
```

主屏截图确认 Demo 和 Chiikawa 两个图标同时存在，且 Chiikawa 悬浮层正常运行。

---

## 7. Pitfalls and Fixes / 踩坑与解决

### 7.1 `struct thread` tail offset mismatch / `struct thread` 尾部偏移不一致

**English**: The biggest trap was assuming iPhone19,2 and iPhone18,3 shared
the exact structure layout because both are 24A446. The V57AP 18,3 kernel has
an 8-byte-smaller thread tail. The failure surfaced as a misleading invalid
pointer during a read-only snapshot. Verify structure offsets per exact
machine kernel, not per OS build alone.

**中文**：最大的坑是认为同为 24A446 的 iPhone19,2 和 iPhone18,3 结构布局完全
一致。V57AP 18,3 内核的 thread 尾部小 8 字节，最终表现为只读快照阶段的
invalid pointer，容易误判。结构偏移必须按精确设备内核验证，不能只按 OS
build 推断。

### 7.2 Xcode 26 SDK vs iOS 27 ABI / Xcode 26 SDK 与 iOS 27 ABI

**English**: The installed Xcode 26.3 / iOS 26.2 SDK defines
`vm_statistics64_data_t` as 40 words (160 bytes), while the iOS 27 kernel uses
68 words (`0x1a0` bytes) and `HOST_VM_INFO64_COUNT = 0x68`. A `_Static_assert`
in `sources/krw/krw.m` catches the mismatch. The local fix is a guarded
preprocessor shim that is inert under an iOS 27 SDK; it should be excluded
from a clean upstream patch.

**中文**：现有 Xcode 26.3 / iOS 26.2 SDK 将 `vm_statistics64_data_t` 定义为
40 words（160 字节），而 iOS 27 内核使用 68 words（`0x1a0` 字节）和
`HOST_VM_INFO64_COUNT = 0x68`，`sources/krw/krw.m` 的 `_Static_assert`
会直接报错。本地用带条件的预处理器 shim 解决；该 shim 在 iOS 27 SDK 下
不会生效，上游补丁中应去掉。

### 7.3 Template subtype admission / 模板 subtype 准入

**English**: `zero_h18_template` has source subtype 11, but the 18,3 ANE
profile advertises subtype 10. The original validation accepted only 7 or the
target subtype, so template loading failed before the exploit ran. Allow the
known retargetable source subtypes (3, 7, 11) and retain the retargeting write
to the actual profile subtype.

**中文**：`zero_h18_template` 的 source subtype 是 11，而 18,3 ANE profile 的
subtype 是 10；原校验只接受 7 或目标 subtype，导致 exploit 运行前模板加载
就失败。改为允许已知可 retarget 的 source subtype（3、7、11），并保留将头部
改写为实际 profile subtype 的逻辑。

### 7.4 Kernelcache download/cache path / kernelcache 下载与缓存路径

**English**: On the first launch the app tried to download the kernelcache and
stalled. Fix: push the exact
`kernelcache.iphone18,3-24A446.im4p` into
`Library/Caches/Kernelcaches/kernelcache.iphone18,3-24A446.im4p` before
launching. Pushing a local directory named `Kernelcaches` into an already
named remote `Library/Caches/Kernelcaches` created a nested
`Kernelcaches/Kernelcaches` directory and still caused a cache miss; push the
file directly after the parent directory exists.

**中文**：首次启动时 App 尝试在线下载 kernelcache 并卡住。解决办法是启动前
把精确的 `kernelcache.iphone18,3-24A446.im4p` 推到
`Library/Caches/Kernelcaches/kernelcache.iphone18,3-24A446.im4p`。如果把
本地 `Kernelcaches` 目录推到同名的远端 `Library/Caches/Kernelcaches`，
会生成嵌套的 `Kernelcaches/Kernelcaches`，仍然 cache miss；父目录存在后
直接推文件即可。

### 7.5 Static-analysis tooling traps / 静态分析工具踩坑

**English**:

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

**中文**：

- `disasm_range.py` 的第二个参数是 **长度** 而不是结束 VA；误传结束地址会
  生成超大反汇编和误导性的空结果。
- 脚本默认读取 18,3 raw kernelcache；对比 19,2 时必须设置 `KC_RAW` 指向
  19,2 文件。
- 手写小端指令字节时曾出现错误；应通过 Python/objdump 解码指令字而不是
  凭感觉拼字节。
- `get_thread_ro` 以 `pacibsp` 开头，函数内第一条 `ldr` 不一定是函数
  入口；应结合调用者和完整反汇编判断。
- 用批量模式交叉验证偏移很有效：19,2 中的 `0x500` TPIDR_EL1 访问与 18,3
  中的 `0x4f8` 在指令形态上对应。

### 7.6 Reboot vs respring / 重启与 respring 的区别

**English**: Respring only restarts the SpringBoard user-space process. It
does not clear kernel-side state such as ANE/transport state, TRO rotations,
retained exception handlers, or the `bulk_session.open` boot-time marker.
After a successful run the log still reports
`target_handler_retained=1 reason=threads-ro-rotated reboot_required=1`; use
a full reboot before a clean retry.

**中文**：respring 只重启 SpringBoard 用户态进程，不会清除内核侧的 ANE/
transport 状态、TRO 轮换、保留的异常处理端口，以及带 boot 时间戳的
`bulk_session.open` 标记。成功运行后日志仍会提示
`target_handler_retained=1 reason=threads-ro-rotated reboot_required=1`；
需要干净重试时应完整重启。

### 7.7 Demo launch needs `--auto-run` / Demo 需要 `--auto-run`

**English**: Without `--auto-run` the SwiftUI app waits on the initial "do it"
button and appears stuck. Launch with:
`xcrun devicectl device process launch --console --terminate-existing
--device <uuid> com.forcequit.demo --auto-run`.

**中文**：不带 `--auto-run` 时 SwiftUI App 会停在初始的 “do it” 按钮，
看起来像卡住。启动命令需要附加 `--auto-run` 参数。

### 7.8 Separate install and icon rules / 独立安装与图标规则

**English**: To preserve the installed Demo, install the variant with a
different bundle ID (`com.forcequit.chiikawa`). App icons must be opaque RGB;
the overlay PNG is intentionally RGBA with transparent rounded corners, using
the original mask so its shape matches the existing `{R}` icon. A JPEG with a
`.image` extension still needs format-aware conversion; the 300×300 source
was resized to 200×200 and given a 1024×1024 opaque app-icon companion.

**中文**：为了保留已安装的 Demo，变体使用独立 bundle ID
（`com.forcequit.chiikawa`）。App 图标必须是不透明 RGB；悬浮 PNG 则故意
使用 RGBA 透明圆角，并复用原蒙版以保持与 `{R}` 图标一致的形状。后缀为
`.image` 的文件实际是 JPEG，需要按实际格式转换；300×300 源图缩到 200×200，
并另生成 1024×1024 不透明 App 图标。

### 7.9 Process and task hygiene / 进程和任务收尾

**English**: Old app processes and background helper jobs can remain after a
test session. The old Terminus process was harmless (Demo completed
normally), but leftover background scripts (for example an old kernel byte
scan) should be terminated during cleanup. A full phone reboot clears the
retained kernel state left by a successful RemoteCall run.

**中文**：测试结束后可能残留旧 App 进程和后台辅助任务。旧的 Terminus 进程
没有造成影响（Demo 正常跑通），但遗留的后台脚本（例如旧的 kernel 字节扫描）
应在收尾时结束。手机完整重启会清掉成功 RemoteCall 后留下的内核侧状态。

---

## 8. Upstream Patch Guidance / 给上游提交补丁的建议

### English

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

### 中文

给上游提交时建议按可审查的粒度拆分：

1. **核心目标支持**：`sources/krw/target_profile.m`、
   `device_profiles/iphone18,3-24a446.json`、`readme.md`、
   `tests/audit_static.py`，以及 `sources/krw/krw.m` 中的模板 subtype 准入
   修正。
2. **Demo RemoteCall 支持**：`demo/app/demo_target.*`、
   `demo/app/demo_run.m`、`demo/app/remotecall/duo_milestone.m`、
   `demo/app/remotecall/offsets_24a94425.h` 和
   `demo/tests/audit_static.py`。

**不要**把以下本地内容放进上游补丁：

- `__IPHONE_OS_VERSION_MAX_ALLOWED < 270000` 的
  `vm_statistics64_data_t` shim（属于本机环境兼容，在 Xcode 27 / iOS 27 SDK
  下会被排除；如需保留，放在本地分支或单独兼容性提交中）；
- `src/main.m` 为抓 Console 加的 `NSLog`；
- Chiikawa target、`demo/app/chiikawa/`、App 图标以及
  `content_view.swift` 的动态标题修改；
- 本地签名 team、DerivedData 和 `~/Projects/Terminus-work` 路径。

上游代码包含 `_Static_assert(sizeof(vm_statistics64_data_t) == 0x1a0, ...)`，
默认按 iOS 27 SDK 布局编译。因此要用不含 shim 的上游补丁做本地编译验证，
需要 Xcode 27（iOS 27 SDK）和其支持的较新 macOS，或者交给上游 CI 做这一步
编译检查。当前主机是 macOS 15.x / Darwin 24.6 上的 Xcode 26.3，预计不能
官方运行 Xcode 27；可选方案是升级 macOS、借用新系统的 Mac/虚拟机，或本地
保留 guarded shim 用于真机验证，同时向上游提交干净补丁。

---

## 9. Reproducibility and Artefacts / 复现与产物

### English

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

### 中文

分支 `feat/iphone18,3-24a446` 上的仓库提交：

- `4574a14` — Add iPhone18,3 24A446 target profile
- `bec4965` — Add iPhone18,3 24A446 RemoteCall Demo target
- `6c19dee` — Add Chiikawa app variant with custom icon and overlay

仓库外的主要本地产物（位于 `~/Projects/Terminus-work`）：

- `device-data/iphone18,3-24A446/kernelcache.iphone18,3-24A446.im4p` 和
  `.raw`（精确 build 的 kernelcache 与 raw 分析副本）
- `device-data/iphone18,3-24A446/derived-profile.txt`（KPF 推导的 profile）
- `tools/disasm_range.py`、`tools/xref_finder.py`、`tools/find_bytes.py`
- `tools/kpf_dump/`（KPF 解析驱动）
- `build-demo.log`、`demo-run-console.log`、`demo-run-console2.log`
- `build-chiikawa.log`、`chiikawa-run-console2.log`
- `overlay-success.png`、`chiikawa-overlay-success.png`、
  `chiikawa-installed.png`
- `chiikawa200-rounded.png`（最终圆角悬浮图片）
- `README.md`（本地运行记录）

常用构建与启动命令：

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
