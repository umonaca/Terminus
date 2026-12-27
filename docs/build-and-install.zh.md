# 编译与安装指南：Terminus 与 Demo (Chiikawa)

## 1. 应用与工程一览

| 工程 | Scheme / Target | Bundle ID | 用途 |
| --- | --- | --- | --- |
| `Terminus.xcodeproj` | `Terminus` | `com.0xjohnny.Terminus` | Terminus 内核读写/KASLR 验证 App |
| `demo/Demo.xcodeproj` | `Chiikawa` | `moe.jabberwocky.chiikawa` | RemoteCall SpringBoard 悬浮层演示 App，使用自定义图标和悬浮图片 |

## 2. 环境要求

- macOS 上的 Xcode 与命令行工具。
- 本仓库当前验证过的构建环境：
  - Xcode 26.3
  - iPhoneOS 26.2 SDK
  - macOS 15.x（Darwin 24.6）
  - Deployment Target 为 iOS 27.0
- `sources/krw/krw.m` 中带有针对旧 SDK 的条件兼容 shim；在 Xcode 26.3 下可以编译。构建时看到 `IPHONEOS_DEPLOYMENT_TARGET` 高于当前 SDK 支持范围的 warning 属于预期现象。
- 一台已连接、已解锁并信任此 Mac 的 iPhone/iPad。
- 设备上已开启 Developer Mode。
- Apple Developer 账号。
- 签名时使用自己的 Team ID。仓库的 `project.pbxproj` **不包含** `DEVELOPMENT_TEAM`，所以需要在构建命令或 Xcode 设置中自行指定。

### 支持的设备和 build

支持是绑定到**精确设备型号 + 精确系统 build** 的，不能只按 iOS 版本判断，也不能混用不同 build 的 kernelcache。两个 App 的支持范围不同。

**Terminus App**（`Terminus.xcodeproj`，`readme.md` 中列出的已验证组合）：

| 设备 | iOS 版本 | Build |
| --- | --- | --- |
| iPad mini (A17 Pro, `iPad16,1`) | 27.2.1 | `24B156` |
| iPhone 11 (`iPhone12,1`) | 27.2.1 | `24B156` |
| iPhone 11 Pro (`iPhone12,3`) | 27.2.1 | `24B156` |
| iPhone SE (2nd generation, `iPhone12,8`) | 27.0.1 | `24A446` |
| iPhone SE (2nd generation, `iPhone12,8`) | 27.2.1 | `24B156` |
| iPhone 17 (`iPhone18,3`) | 27.0.1 | `24A446` |
| iPhone 18 Pro (`iPhone19,2`) | 27.0.1 | `24A446` |
| iPhone Duo (`iPhone19,4`) | 27.1 | `24A94425` |

**Demo / Chiikawa App**（`demo/Demo.xcodeproj` 的 `Chiikawa` target，当前真机已验证的 RemoteCall 组合）：

| 设备 | iOS 版本 | Build |
| --- | --- | --- |
| iPhone 17 (`iPhone18,3`) | 27.0.1 | `24A446` |

本文档仅列出当前真机已验证的组合。

未支持的组合会 fail closed；iOS 27.3 已修复相关 ANE 漏洞，不在支持范围内。

## 3. 获取源码并确认设备

```sh
git clone --branch feat/iphone18,3-24a446 <REPOSITORY_URL> Terminus
cd Terminus
```

列出已连接的设备，找到用于 `--device` 的设备标识符：

```sh
xcrun devicectl list devices
```

后文用 `<DEVICE_UUID>` 表示该标识符。也可以运行：

```sh
xcrun devicectl device info details --device <DEVICE_UUID>
```

可选地先运行静态审计：

```sh
python3 tests/audit_static.py
python3 demo/tests/audit_static.py
```

## 4. 签名说明

将后文的 `<TEAM_ID>` 替换成你的 Apple Developer Team ID，例如：

```sh
export TEAM_ID=ABCDE12345
```

如果本机还没有对应 provisioning profile，可以先打开一次 Xcode 工程，在对应 target 的 **Signing & Capabilities** 中选择 Team，让 Xcode 自动生成 wildcard profile；或者在命令行加入 `-allowProvisioningUpdates`。

## 5. 编译 Terminus App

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

Terminus 是内核原语验证 App，界面中的按钮是 `RUN TESTS`；也可以带 `--auto` 自动开始。首次运行同样会通过 `sources/krw` 检查/下载精确 build 的 kernelcache（状态显示在 App 日志/控制台中）。

## 6. 编译 Chiikawa App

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

## 7. 安装到设备

```sh
xcrun devicectl device install app --device <DEVICE_UUID> \
  build-Terminus/Build/Products/Debug-iphoneos/Terminus.app

xcrun devicectl device install app --device <DEVICE_UUID> \
  build-Chiikawa/Build/Products/Debug-iphoneos/Chiikawa.app
```

## 8. 启动与运行

### Terminus App

手动运行时点击 `RUN TESTS`，或者用 `--auto` 自动启动：

```sh
xcrun devicectl device process launch --console --terminate-existing \
  --device <DEVICE_UUID> com.0xjohnny.Terminus --auto
```

### Chiikawa

手动运行时点击 `do it`，或者用 `--auto-run` 自动执行完整流程：

```sh
xcrun devicectl device process launch --console --terminate-existing \
  --device <DEVICE_UUID> moe.jabberwocky.chiikawa --auto-run
```

不带 `--auto-run` 时，App 会停在初始的 `do it` 按钮，看起来像卡住；这不是失败。

RemoteCall 成功后会输出类似：

```text
RC DUO CALL overlay=PASS ... restore=outer-run-loop
RC DUO PASS function=remote-call ...
```

此时悬浮图标会留在 SpringBoard 上，而 App 本身会退出。日志还会显示：

```text
RC DUO CLEANUP ... reboot_required=1
```

再次运行 RemoteCall 之前需要**完整重启手机**。仅仅 respring（重启 SpringBoard）不会清除内核侧保留状态。

## 9. kernelcache 下载、缓存与 fallback

全新安装的 App 不包含 kernelcache 二进制，首次运行（`krw_init`）时需要准备与当前设备和 build 完全匹配的 kernelcache：

1. 先检查是否已有本地 slide 缓存或缓存的 kernelcache；
2. 如果缺少，使用 `libgrabkernel2` / `partial` 通过 HTTP Range 从 Apple 固件 CDN 读取 IPSW 中的 `BuildManifest.plist` 和对应 kernelcache；
3. 对 iPhone 18,3 / iOS 27.0.1 / `24A446`，最终下载的 IM4P 文件为：

   ```text
   kernelcache.iphone18,3-24A446.im4p
   23,390,449 字节（约 22.3 MiB）
   ```

   它来自约 11.9 GiB 的完整 IPSW，但 App **不会下载整个 IPSW**；
4. 下载完成后校验文件大小和 SHA-256，再开始 KASLR disclosure；
5. 下载结果缓存在 App 容器中：

   ```text
   Library/Caches/Kernelcaches/kernelcache.iphone18,3-24A446.im4p
   ```

   后续运行会直接命中 `KASLR KERNELCACHE cache HIT`，不会重复下载；卸载 App 或清空容器后会重新下载。

如果在线固件信息查询或 CDN 下载失败，或下载结果校验不通过，`krw.m` 会使用 target profile 中硬编码的精确 build fallback 参数重试：Apple CDN 上的 IPSW URL、board，以及可选的大小和 SHA-256（iPhone 18,3 已配置全部字段）。fallback 不包含 Apple 固件本体，只是下载地址和校验信息。

Chiikawa 在下载期间会显示：

```text
downloading kernelcache...
Downloading the required kernelcache.
Keep the app open.
```

下载完成并开始 KASLR disclosure 后，标题会回到 `defeating kASLR...`。根 Terminus App 的下载状态显示在日志输出中，没有单独的 SwiftUI 下载提示。

## 10. 常见问题

### `failed — reboot and try again`

先完整重启手机后重试；同时检查：

- 设备型号和系统 build 是否在支持列表中；
- 网络是否能访问 `updates.cdn-apple.com`（以及在线查询用的 `api.appledb.dev`）；
- 第一次下载是否完成且 SHA-256 校验通过。

### 界面停在 `do it`

App 没有 `--auto-run` 时会等待用户点击按钮；可以手动点击，或者带 `--auto-run` 启动。

### RemoteCall 期间发生 respring

RemoteCall 会持续占用 SpringBoard 主线程；在系统刚重启或负载较高时，SpringBoard 可能被 watchdog 终止而触发 respring。完整重启设备，等待系统稳定后再运行；respring 后也应完整重启再重试。

### 需要清理已安装的 App

重新安装会使用新的 App 容器，因此会再次触发首次 kernelcache 下载。
