# iPhone 17（iPhone18,3）/ iOS 27.0.1（24A446）适配记录

本文记录在保留现有 macOS / Xcode 26 构建环境的前提下，将 Terminus 及其
RemoteCall Demo 适配到 iPhone 17（`iPhone18,3`，V57AP，iOS 27.0.1 build
`24A446`）时的思路、实现、验证过程和踩过的坑。

---

## 1. 范围与结果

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

## 2. 环境与设备事实

| 项目 | 值 |
| --- | --- |
| 设备 | iPhone 17，`ProductType=iPhone18,3`，board `V57AP` |
| 系统 | iOS 27.0.1，build `24A446` |
| Kernel UUID | `A5A62616-FA9C-337E-9C97-41BB2D427C63` |
| Kernelcache IM4P SHA-256 | `594bb83a240f165b2f7494e442287c4957ac60b45034588cbffaf8bc7b88ae8f` |
| Raw kernelcache SHA-256 | `349c4692a6a85df0d396681f28d2d48dc04b95c6d60df0f94d84501e3d0c57e3` |
| 静态内核基址 | `0xfffffe000700c000` |
| Text-exec 基址 | `0xfffffe000ab44000` |
| ANE interface | `AppleH16ANEInterface`，HWX CPU subtype `10` |
| 主机工具链 | Xcode 26.3，iPhoneOS 26.2 SDK，macOS 15.x（Darwin 24.6） |
| 签名 | Team `7U98AG2JMJ`，wildcard provisioning profile，`ARCHS=arm64e` |
| Demo bundle ID | `com.forcequit.demo` |
| Chiikawa bundle ID | `moe.jabberwocky.chiikawa` |

所有地址和偏移都从该精确 build 的 raw kernelcache 推导；精确的 IM4P
kernelcache 被预先推入 App 容器缓存，避免真机测试依赖在线固件下载。

---

## 3. 工作思路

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

## 4. 核心 Terminus Profile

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

## 5. RemoteCall Demo 适配

### 5.1 目标选择和全局变量覆盖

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

### 5.2 V57AP 的 `struct thread` 小了 8 字节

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

### 5.3 失败现象和根因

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

### 5.4 验证结果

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

## 6. 本地 Chiikawa App 变体

自定义 App 以独立的 `Chiikawa` Xcode target 实现，而不是修改已安装的 Demo：

- Bundle ID：`moe.jabberwocky.chiikawa`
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

## 7. 踩坑与解决

### 7.1 `struct thread` 尾部偏移不一致

最大的坑是认为同为 24A446 的 iPhone19,2 和 iPhone18,3 结构布局完全一致。
V57AP 18,3 内核的 thread 尾部小 8 字节，最终表现为只读快照阶段的
invalid pointer，容易误判。结构偏移必须按精确设备内核验证，不能只按 OS
build 推断。

### 7.2 Xcode 26 SDK 与 iOS 27 ABI

现有 Xcode 26.3 / iOS 26.2 SDK 将 `vm_statistics64_data_t` 定义为
40 words（160 字节），而 iOS 27 内核使用 68 words（`0x1a0` 字节）和
`HOST_VM_INFO64_COUNT = 0x68`，`sources/krw/krw.m` 的 `_Static_assert`
会直接报错。本地用带条件的预处理器 shim 解决；该 shim 在 iOS 27 SDK 下
不会生效，上游补丁中应去掉。

### 7.3 模板 subtype 准入

`zero_h18_template` 的 source subtype 是 11，而 18,3 ANE profile 的
subtype 是 10；原校验只接受 7 或目标 subtype，导致 exploit 运行前模板加载
就失败。改为允许已知可 retarget 的 source subtype（3、7、11），并保留将头部
改写为实际 profile subtype 的逻辑。

### 7.4 kernelcache 在线下载、缓存路径与 fallback

首次启动曾遇到在线下载停滞；当时通过预推精确
`kernelcache.iphone18,3-24A446.im4p` 到
`Library/Caches/Kernelcaches/kernelcache.iphone18,3-24A446.im4p` 绕过。
如果把本地 `Kernelcaches` 目录推到同名的远端
`Library/Caches/Kernelcaches`，会生成嵌套的
`Kernelcaches/Kernelcaches`，仍然 cache miss；父目录存在后直接推文件即可。

后续排查发现不同网络/CDN 边缘节点对 Range 请求的响应不一致：部分边缘节点
在 HEAD 响应中不返回可选的 `Accept-Ranges` 头，但 Range GET 仍返回 206。
`third_party/partial/src/partial.m` 原先把缺失该头等同于不支持 Range；现在
只在服务器明确声明非 `bytes` 时拒绝，并继续由 `_getBytesInRange` 校验每个
响应都是 206 Partial Content。

目标 profile 还记录精确 build 的下载元数据：`board`、`firmwareURL`、
`kernelcacheSize`、`kernelcacheSHA256`。在线 firmware 元数据查询失败或
下载镜像无效时，App 会用 profile 中的 `firmwareURL` 重试（通过
`libgrabkernel2` 的 `grab_kernelcache_from_url`），并在校验文件大小和
IM4P SHA-256 后才使用。当前为 `iphone18,3-24A446`（23,390,449 字节，
SHA-256 `594bb83a...`）和 `iphone19,2-24A446` 记录了已知参数；在线查询和
fallback 两条路径均已真机验证。

### 7.5 静态分析工具踩坑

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

### 7.6 重启与 respring 的区别

respring 只重启 SpringBoard 用户态进程，不会清除内核侧的 ANE/transport
状态、TRO 轮换、保留的异常处理端口，以及带 boot 时间戳的
`bulk_session.open` 标记。成功运行后日志仍会提示
`target_handler_retained=1 reason=threads-ro-rotated reboot_required=1`；
需要干净重试时应完整重启。

### 7.7 Demo 需要 `--auto-run`

不带 `--auto-run` 时 SwiftUI App 会停在初始的 “do it” 按钮，看起来像卡住。
启动命令需要附加 `--auto-run` 参数：
`xcrun devicectl device process launch --console --terminate-existing
--device <uuid> com.forcequit.demo --auto-run`。

### 7.8 独立安装与图标规则

为了保留已安装的 Demo，变体使用独立 bundle ID
（`moe.jabberwocky.chiikawa`）。App 图标必须是不透明 RGB；悬浮 PNG 则故意
使用 RGBA 透明圆角，并复用原蒙版以保持与 `{R}` 图标一致的形状。后缀为
`.image` 的文件实际是 JPEG，需要按实际格式转换；300×300 源图缩到 200×200，
并另生成 1024×1024 不透明 App 图标。

### 7.9 进程和任务收尾

测试结束后可能残留旧 App 进程和后台辅助任务。旧的 Terminus 进程没有造成
影响（Demo 正常跑通），但遗留的后台脚本（例如旧的 kernel 字节扫描）应在
收尾时结束。手机完整重启会清掉成功 RemoteCall 后留下的内核侧状态。

---

## 8. 给上游提交补丁的建议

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

## 9. 复现与产物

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
