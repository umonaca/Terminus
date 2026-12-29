# 编译与安装指南：Terminus 与 Chiikawa（v2）

## 1. 工程与应用

| 工程 | Scheme / Target | Bundle ID | 说明 |
| --- | --- | --- | --- |
| `Terminus.xcodeproj` | `Terminus` | `com.0xjohnny.Terminus` | 上游动态 KASLR / 内核读写验证 App |
| `demo/Demo.xcodeproj` | `Chiikawa` | `moe.jabberwocky.chiikawa` | 定制 App：自定义图标、悬浮图片和下载提示 |
| `demo/Demo.xcodeproj` | `Demo` | `com.forcequit.demo` | 上游原版 Demo；v2 仅补齐 HWX 模板资源，保留用于对照 |

本文中的 “Chiikawa” 指 `demo/Demo.xcodeproj` 里的 `Chiikawa` target。

## 2. 分支与上游基线

本仓库当前使用 `v2` 分支。它直接基于上游 `Revealer-team/Terminus` 的 `origin/main`（本次整合时基线为 `b13ceb9`），内核技术细节完全跟随上游：

- 从精确 kernelcache 自动推导内核布局；
- 按实时 ANE CPU subtype / 驱动几何选择模型与 carrier；
- RemoteCall 在运行时从内核读取验证进程、任务、线程和 IPC 布局；
- 不再加载固定偏移 profile，也不维护运行期设备白名单。

本分支只保留辅助性定制：Chiikawa 的图标/悬浮图片/下载 UI、`demo/` 的 HWX 模板资源补齐、kernelcache 下载兼容与 fallback、旧 SDK 编译兼容，以及本地文档/审计脚本。

```sh
git clone --branch v2 <REPOSITORY_URL> Terminus
cd Terminus
```

## 3. 环境要求

- macOS 上的 Xcode 与命令行工具。
- 本仓库验证过的构建环境：
  - Xcode 26.3
  - iPhoneOS 26.2 SDK
  - macOS 15.x（Darwin 24.6）
  - Deployment Target 为 iOS 27.0
- `sources/krw/krw_sdk_compat.h` 通过 `sources/krw/krw_internal.h` 引入，为旧 SDK 提供 iOS 27 的 `HOST_VM_INFO64` 布局，因此在 Xcode 26.3 下可以编译。构建时出现 `IPHONEOS_DEPLOYMENT_TARGET` 高于当前 SDK 支持范围的 warning 属于预期现象。
- 一台已连接、已解锁并信任此 Mac 的 iPhone/iPad。
- 设备上已开启 Developer Mode。
- Apple Developer 账号与可用的签名 Team ID。仓库的 `project.pbxproj` **不包含** `DEVELOPMENT_TEAM`，需要在构建命令或 Xcode 签名设置中自行指定。

### 支持的设备和 build

Terminus 与 Chiikawa 共用上游同一套动态内核实现；Chiikawa 不再限定在单一设备。下表列出目前有明确真机测试记录的组合：其中 iPhone 17 为本项目的真机测试记录，其余为上游 `readme.md` 记录的真机验证组合。

| 设备 | iOS 版本 | Build | 真机测试记录 |
| --- | --- | --- | --- |
| iPad mini (A17 Pro, `iPad16,1`) | 27.2.1 | `24B156` | 上游 Terminus 真机验证 |
| iPhone 11 (`iPhone12,1`) | 27.2.1 | `24B156` | 上游 Terminus 真机验证 |
| iPhone 11 Pro (`iPhone12,3`) | 27.2.1 | `24B156` | 上游 Terminus 真机验证 |
| iPhone 11 Pro Max (`iPhone12,5`) | 27.2.1 | `24B156` | 上游 Terminus 真机验证 |
| iPhone SE (2nd generation, `iPhone12,8`) | 27.0.1 | `24A446` | 上游 Terminus 真机验证 |
| iPhone SE (2nd generation, `iPhone12,8`) | 27.2.1 | `24B156` | 上游 Terminus 真机验证 |
| iPhone 17 (`iPhone18,3`) | 27.0.1 | `24A446` | 本项目 Terminus / Chiikawa 真机测试 |
| iPhone 18 Pro (`iPhone19,2`) | 27.0.1 | `24A446` | 上游 Terminus 与 Demo RemoteCall 真机验证 |
| iPhone Duo (`iPhone19,4`) | 27.1 | `24A94425` | 上游 Terminus 真机验证 |

目前仅在以上设备/build 组合上有真机测试记录；未列出的组合没有做额外真机测试，但也不会仅因未列出而被硬编码拒绝。运行时会根据精确 kernelcache 和实时 ANE 描述自动判断支持范围，无法确认时 fail closed，因此未验证组合可能可用，也可能失败，需要自行在真机上确认。

支持绑定到**精确设备型号 + 精确系统 build**，不能只按 iOS 版本判断，也不能混用不同 build 的 kernelcache。iOS 27.3 修复了相关 ANE 解析和 LZFSE 漏洞，不在支持范围内；iOS 26.x 与 iOS 18.x 不受该漏洞影响。

## 4. 确认设备

列出已连接的设备，找到用于 `--device` 的标识符：

```sh
xcrun devicectl list devices
```

后文用 `<DEVICE_UUID>` 表示该标识符。也可以查看设备详情：

```sh
xcrun devicectl device info details --device <DEVICE_UUID>
```

可选地先运行静态审计：

```sh
python3 tests/audit_static.py
python3 demo/tests/audit_static.py
```

## 5. 签名说明

将后文的 `<TEAM_ID>` 替换成你的 Apple Developer Team ID，例如：

```sh
export TEAM_ID=ABCDE12345
```

如果本机还没有对应的 provisioning profile，可以先打开一次 Xcode 工程，在对应 target 的 **Signing & Capabilities** 中选择 Team，让 Xcode 自动生成 wildcard profile；或者在命令行加入 `-allowProvisioningUpdates`。

## 6. 编译 Terminus App

```sh
xcodebuild -project Terminus.xcodeproj -scheme Terminus \
  -configuration Debug -destination generic/platform=iOS \
  -derivedDataPath build-Terminus \
  -allowProvisioningUpdates \
  DEVELOPMENT_TEAM=<TEAM_ID> build
```

产物：

```text
build-Terminus/Build/Products/Debug-iphoneos/Terminus.app
```

本轮上游版 Terminus 会在 `viewDidAppear` 中自动开始初始化，不再使用 `--auto`。界面顶部显示 `Initializing kernel read/write.`，按钮会经历 `INITIALIZING`、`READY` 或 `TRY AGAIN`，停止后回到 `START`；下载 kernelcache、KASLR 推导和内核初始化状态显示在 App 的文本日志中。App 进入后台时会在 `sceneDidEnterBackground` 中尝试清理内核状态。

## 7. 编译 Chiikawa App

```sh
xcodebuild -project demo/Demo.xcodeproj -scheme Chiikawa \
  -configuration Debug -destination generic/platform=iOS \
  -derivedDataPath build-Chiikawa \
  -allowProvisioningUpdates \
  DEVELOPMENT_TEAM=<TEAM_ID> build
```

产物：

```text
build-Chiikawa/Build/Products/Debug-iphoneos/Chiikawa.app
```

`Chiikawa` target 与上游 `Demo` target 使用同一份源码和 12 个 HWX 模板资源；区别是 `Chiikawa` 使用 `demo/app/chiikawa/Info.plist`、自定义 AppIcon 和 `demo/app/chiikawa/revealer_squircle.png`。上游 `Demo` target 仍可单独编译。

## 8. 安装到设备

```sh
xcrun devicectl device install app --device <DEVICE_UUID> \
  build-Terminus/Build/Products/Debug-iphoneos/Terminus.app

xcrun devicectl device install app --device <DEVICE_UUID> \
  build-Chiikawa/Build/Products/Debug-iphoneos/Chiikawa.app
```

## 9. 启动与运行

### Terminus App

打开 App 后会自动初始化，不需要额外参数：

```sh
xcrun devicectl device process launch --console --terminate-existing \
  --device <DEVICE_UUID> com.0xjohnny.Terminus
```

### Chiikawa

手动运行时点击 `do it`，或者带 `--auto-run` 自动执行完整流程：

```sh
xcrun devicectl device process launch --console --terminate-existing \
  --device <DEVICE_UUID> moe.jabberwocky.chiikawa --auto-run
```

不带 `--auto-run` 时，App 会停在初始的 `do it` 按钮，看起来像卡住；这不是失败。

Chiikawa 还保留上游的两个自检参数：

```sh
xcrun devicectl device process launch --console --terminate-existing \
  --device <DEVICE_UUID> moe.jabberwocky.chiikawa --krw-self-test

xcrun devicectl device process launch --console --terminate-existing \
  --device <DEVICE_UUID> moe.jabberwocky.chiikawa --rc-getpid-only
```

`--krw-self-test` 会初始化 KRW、验证当前 RemoteCall 布局和 socket carrier，并在恢复状态后退出；`--rc-getpid-only` 只对 SpringBoard 执行一次 `getpid` RemoteCall，不创建悬浮层，并在报告结果前恢复状态。

RemoteCall 成功后会输出类似：

```text
RC DUO CALL overlay=PASS ... restore=outer-run-loop
RC DUO PASS function=remote-call ... handler=cleared
```

此时悬浮图标会留在 SpringBoard 上，而 App 本身会退出。如果日志出现：

```text
RC DUO CLEANUP ... reboot_required=1
```

或者 `Documents/bulk_session.open` 在运行结束后仍然存在，说明内核侧状态未完全恢复。再次运行 RemoteCall 之前需要**完整重启手机**。仅仅 respring（重启 SpringBoard）不会清除内核侧保留状态。

## 10. kernelcache 下载、缓存与 fallback

上游动态推导仍然需要与当前设备和 build 完全匹配的 kernelcache。全新安装的 App 不包含 kernelcache 二进制，首次冷启动（`krw_init`）流程如下：

1. 先检查当前启动绑定下的 slide + 推导布局缓存 `Documents/krw-slide-cache.plist`。如果命中，会输出 `KASLR and derived target cache accepted`，不再需要本次启动的 kernelcache。
2. 没有命中时，检查 App bundle 内是否带有 `kernelcache.<machine>-<build>` 或 `kernelcache`；有则输出 `KASLR using bundled exact-build kernelcache`。
3. 否则检查 App 容器中的精确 build 缓存：

   ```text
   Library/Caches/Kernelcaches/kernelcache.<machine>-<build>.im4p
   ```

   已有缓存时输出 `KASLR using cached exact-build kernelcache`；如果缓存被拒绝，会输出 `KASLR cached kernelcache rejected; downloading a fresh copy` 并重新下载。
4. 缓存不存在时输出 `KASLR downloading exact <machine>/<build> kernelcache (board=<board>)`，使用 `libgrabkernel2` / `partial` 通过 HTTP Range 请求从 Apple 固件 CDN 获取 `BuildManifest.plist` 和对应 kernelcache，不会下载整个 IPSW。
5. 对 iPhone 17 / iOS 27.0.1 / `24A446`，下载的 IM4P 文件为：

   ```text
   kernelcache.iphone18,3-24A446.im4p
   23,390,449 字节（约 22.3 MiB）
   SHA-256: 594bb83a240f165b2f7494e442287c4957ac60b45034588cbffaf8bc7b88ae8f
   ```

   它来自约 11.9 GiB 的完整 IPSW，但 App **只下载所需元数据和 kernelcache**。
6. 下载完成后，下载器会检查文件至少 1 MiB；如果命中了 fallback 元数据且其中配置了精确大小或 SHA-256，还会严格校验这些字段（iPhone 17 / `24A446` 已配置全部字段）。随后 `kslide_resolve` 还会校验 kernel UUID 或 `kern.version`，再开始 KASLR disclosure 与目标布局推导。
7. 下载结果会保留在 App 容器的 `Library/Caches/Kernelcaches/` 中。卸载 App 或清空容器后会重新下载。

如果在线固件信息查询或 CDN 下载失败，或下载结果校验不通过，`sources/krw/krw.m` 会输出：

```text
KASLR kernelcache online lookup failed or image invalid; trying fallback firmware URL
```

并改用下载器内置的 fallback 元数据重试。fallback 元数据当前包含：

- `iPhone18,3 / 24A446`：board `V57AP`、Apple CDN 上的精确 IPSW URL、文件大小 `23390449` 字节和 SHA-256；
- `iPhone19,2 / 24A446`：board `V63AP` 和精确 IPSW URL（未配置大小/SHA-256）。

`hw.target` 被隐藏时也会使用对应 fallback board。该表只用于 kernelcache 下载与校验，**不参与内核布局或 exploit 选择，也不是运行期设备 profile**；fallback 不包含 Apple 固件本体，只提供下载地址和校验信息。下载内容无效或过小时会被删除，并输出 `KASLR kernelcache download failed`。

`third_party/partial` 对 `Accept-Ranges` 头做了兼容：某些 CDN 边缘节点或代理会省略这个头但仍能返回合法的 206 响应，因此只有服务器明确声明不支持范围请求时才拒绝；每个分片响应仍严格校验 HTTP 206。

Chiikawa 在下载期间会显示：

```text
downloading kernelcache...
Downloading the required kernelcache.
Keep the app open.
```

下载完成并开始 KASLR disclosure 后，标题会回到 `defeating kASLR...`。根 Terminus App 的下载状态显示在文本日志中，没有单独的 SwiftUI 下载提示。

## 11. 常见问题

### `failed — reboot and try again`

先完整重启手机后重试；同时检查：

- 设备型号和系统 build 是否在支持的组合列表中，以及 kernelcache 是否与精确 build 匹配；
- 网络是否能访问 `updates.cdn-apple.com` 和在线固件查询服务；
- 是否需要等待 fallback 下载重试完成；
- 日志中是否有 `KASLR kernelcache download failed`、校验失败或目标推导失败的信息。

### 界面停在 `do it`

Chiikawa 没有带 `--auto-run` 时会等待用户点击按钮；可以手动点击，或者带 `--auto-run` 启动。Terminus 会在打开后自动开始初始化，正常情况下不会停在等待按钮的状态。

### RemoteCall 期间发生 respring

RemoteCall 会持续占用 SpringBoard 主线程；在系统刚重启或负载较高时，SpringBoard 可能被 watchdog 终止而触发 respring。完整重启设备，等待系统稳定后再运行；respring 后也应完整重启再重试。

### 清理状态或重新安装

如果 App 退出后仍有残留的 `Documents/bulk_session.open`，或者日志要求 `reboot_required=1`，请完整重启后再试。重新安装会使用新的 App 容器，因此会再次触发首次 kernelcache 下载。

### 编译时出现 deployment target warning

`IPHONEOS_DEPLOYMENT_TARGET` 为 iOS 27.0，而 Xcode 26.3 自带的 iPhoneOS 26.2 SDK 只声明支持到更低的版本；该 warning 不影响编译产物，属于预期现象。
