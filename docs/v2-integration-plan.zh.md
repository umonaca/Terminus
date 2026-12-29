# v2 上游整合方案与记录

## 目标

以 `Revealer-team/Terminus` 最新 `origin/main` 为技术基线，保留我们真正需要的外围功能和优化：

- 一个可用的 Terminus App（内核读写/KASLR 验证）。
- 一个保留自定义图标、悬浮图片和下载提示的 Chiikawa App。
- kernelcache 下载兼容和 fallback 优化。
- 当前机器（Xcode 26.3 / iPhoneOS 26.2 SDK）可编译。
- 不在本分支维护固定内核偏移或设备 profile；内核布局和 RemoteCall 布局全部交给上游动态推导系统。

旧分支 `feat/iphone18,3-24a446` 保留作历史备份。

## 上游架构变化（截至 `b13ceb9`）

上游从 `b575637` 之后新增了 21 个 commit，核心变化包括：

- 删除运行时的 `target_profile.*`、`preflight.*`、固定 offsets 和旧的固定 RemoteCall 目标表。
- 新增 `sources/kaslr/kernel_layout.c`，从精确 kernelcache 自动推导内核布局。
- 新增 `sources/krw/target.m`、`hwx_layout.m`、`krw_socket.m`、`krw_bulk.m`、`krw_ane_read.m`、`krw_ane_write.m` 等动态目标/carrier 实现。
- RemoteCall 改为在运行时通过内核读取验证进程、任务、线程和 IPC 布局，不再按 `machine/build` 选择固定偏移。
- KASLR 仍然需要精确 build 的 kernelcache；冷启动通过 `libgrabkernel2` 下载并缓存。

由此得出：旧分支上的固定 iPhone 18,3 offset、`target_profile` 和固定 RemoteCall target 都不应合入 v2。

## 必须保留的兼容补丁

上游当前源码在 Xcode 26.3 + iPhoneOS 26.2 SDK 下会编译失败，因为：

```text
krw_bulk.m:20: error: static assertion failed:
HOST_VM_INFO64_COUNT == 0x68
```

`krw_ane_read.m` 也有相同的 `HOST_VM_INFO64_COUNT` / `vm_statistics64_data_t` 断言。

处理方式：新增 `sources/krw/krw_sdk_compat.h`，在旧 SDK 下提供与 iOS 27 一致的 0x68 integer words 布局，并在 `krw_internal.h` 中引入，供相关源文件共用。该方案已通过临时强制 include 验证：

- 上游 Terminus：BUILD SUCCEEDED
- 上游 Demo：BUILD SUCCEEDED

## 需要移植的定制项

### Chiikawa

- 从旧分支恢复 `demo/app/chiikawa/`：
  - `Info.plist`，`CFBundleDisplayName = Chiikawa`
  - 自定义 AppIcon Assets
  - 自定义 `revealer_squircle.png`
- 基于新的上游 `demo/Demo.xcodeproj` 重新创建 `Chiikawa` target，不直接套用旧 pbxproj。
- Bundle ID 保持 `moe.jabberwocky.chiikawa`。
- 保留上游新增的 `--krw-self-test` 和 `--rc-getpid-only` 行为。
- UI 增加：
  - `DemoPhaseDownloading = 9`
  - `downloading kernelcache...`
  - `Downloading the required kernelcache.\nKeep the app open.`
  - 导航标题从 Info.plist 的 `CFBundleDisplayName` 读取。
- `demo_run.m` 的日志匹配要适配上游新日志字符串：
  - `KASLR downloading exact ...` → 下载阶段
  - `KASLR exact-build kernelcache ready` / `KASLR using cached exact-build kernelcache` / `KASLR disclosure and target derivation starting` → KASLR 阶段
  - `KASLR resolved; preparing kernel access` / `KASLR and derived target cache accepted` → exploit 阶段
- 上游 `demo_run.m` 当前仍匹配旧的 `KASLR RESOLVED` / `KASLR CACHE HIT`，新 `krw.m` 已不再输出这些字符串；移植时一并更新。

### kernelcache 下载优化

基于上游新的下载流程移植旧分支行为，不重新引入运行时 device profile：

- `third_party/partial/src/partial.m`：允许缺失 `Accept-Ranges`，继续严格校验 HTTP 206。
- `third_party/libgrabkernel2/src/grabkernel.m` / include：增加 `grab_kernelcache_from_url`。
- `sources/krw/krw.m`：
  - 增加仅用于下载器的精确 build fallback 元数据：
    - `iPhone18,3 / 24A446`：board `V57AP`、IPSW URL、文件大小 23,390,449 字节、SHA-256
    - `iPhone19,2 / 24A446`：board `V63AP`、IPSW URL
  - `hw.target` 被隐藏时使用 fallback board。
  - 下载后校验最小大小、可选精确大小和 SHA-256。
  - 在线查询/下载失败或校验失败时，删除无效文件并改用直接 IPSW URL 重试。
  - 下载失败时清理缓存文件，避免后续误用。

该表只服务 kernelcache 下载，不参与内核布局或 exploit 选择。

### Demo / Chiikawa 模板资源

上游已为根 Terminus 工程加入 5 个新 HWX 模板，但 `demo/Demo.xcodeproj` 的 Resources 阶段遗漏了：

- `read_h13_template.hwx`
- `read_s6_template.hwx`
- `read_s9_template.hwx`
- `zero_s6_template.hwx`
- `zero_s9_template.hwx`

在 v2 中同时补齐 Demo target 和新建的 Chiikawa target 的资源列表。

## 已验证的离线结论

- 上游静态审计基线通过：
  - `python3 tests/audit_static.py`
  - `python3 demo/tests/audit_static.py`
- 上游 `tests/kernel_layout_probe.c` 对本地精确 iPhone 17 kernelcache（解压后的 raw）可成功解析并通过校验：
  - `static=0xfffffe000700c000`
  - `image=0x49b8000`
  - `generation=16`
  - `scratch=0xfffffe000b995ee0`
  - redirect geometry：`post=0x2710 low=237 high=238 write=93/94`
- 这与 `target.m` 支持的 H16 + redirect geometry 路径兼容；但最终仍需在真机验证 KASLR、ANE 初始化和 RemoteCall。

## 文件处理清单

采用上游文件，不做旧固定偏移合并：

- `sources/krw/target_profile.*`
- `device_profiles/iphone18,3-24a446.json`
- `demo/app/remotecall/offsets_24a94425.h` 及旧固定偏移改动
- 旧 `demo/app/demo_target.m` 中的设备检查
- 旧 port notes 文档（旧分支保留）

需要新增/修改：

- `sources/krw/krw_sdk_compat.h` + include
- `sources/krw/krw.m`
- `third_party/partial/src/partial.m`
- `third_party/libgrabkernel2/**`
- `demo/app/chiikawa/**`
- `demo/Demo.xcodeproj/project.pbxproj`
- `demo/app/{bridging_header.h,content_view.swift,demo_run.m}`
- `tests/audit_static.py`
- `demo/tests/audit_static.py`
- `docs/build-and-install.{zh,en}.md`
- `.gitignore`（保留本地 AGENTS/CLAUDE 排除规则）

## 真实设备验证计划

1. 静态审计通过。
2. Xcode 26.3 编译 Terminus 与 Chiikawa（先不签名/再按需签名安装）。
3. 在 iPhone 17 / iOS 27.0.1 / `24A446` 上：
   - Terminus 自动启动、首次下载/缓存 kernelcache、动态布局推导、KASLR、KRW 初始化；
   - Chiikawa 首次下载 UI 提示、RemoteCall 悬浮层、退出和清理；
   - 必要时按流程完整重启后复测。
4. 根据真机结果补充文档中的验证设备说明。

## 文档口径

- Terminus：沿用上游动态推导说明；支持列表以上游 `readme.md` 的已验证组合为基础，真机验证 iPhone 17 后再补充。
- Chiikawa：不再写成只支持一台设备；说明其复用上游动态推导，并列出当前已完成真机测试的设备组合；其他上游支持的组合可能可用但需实际验证。

## 当前执行状态（2026-12-29）

- 已完成 v2 代码整合：Chiikawa target、12 个 HWX 模板资源、SDK 兼容 shim、kernelcache 下载 fallback、下载 UI 与日志阶段匹配、静态审计。
- `python3 tests/audit_static.py` 与 `python3 demo/tests/audit_static.py` 均通过。
- Xcode 26.3（iPhoneOS 26.2 SDK）下 Terminus、Demo、Chiikawa 三个 target 的无签名编译均成功；Chiikawa.app 包含全部 12 个 HWX 模板及自定义 Info.plist / AppIcon / revealer_squircle.png。
- 待真机验证：iPhone 17 / iOS 27.0.1 / `24A446` 上的首次/缓存 kernelcache 流程、动态布局推导、Terminus 自动初始化、Chiikawa RemoteCall 与退出清理。
