#!/usr/bin/env python3

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "app"
KRW = ROOT.parent / "sources" / "krw"


def read(path: Path) -> str:
    return path.read_text(errors="strict")


def main() -> None:
    project = read(ROOT / "Demo.xcodeproj" / "project.pbxproj")
    assert "PRODUCT_BUNDLE_IDENTIFIER = com.forcequit.demo;" in project
    assert "PRODUCT_BUNDLE_IDENTIFIER = moe.jabberwocky.chiikawa;" in project
    assert "name = Demo;" in project
    assert "name = Chiikawa;" in project
    assert "DEVELOPMENT_TEAM" not in project
    assert "/Users/" not in project
    assert "../sources/krw" in project
    assert "../sources/kaslr" in project
    assert "kaslr_slide.c in Sources" in project
    assert "grabkernel.m in Sources" in project
    assert (KRW / "krw.m").is_file()
    chiikawa_plist = read(APP / "chiikawa" / "Info.plist")
    assert "<key>CFBundleDisplayName</key>\n    <string>Chiikawa</string>" in chiikawa_plist
    chiikawa_icon = (APP / "chiikawa" / "Assets.xcassets" / "AppIcon.appiconset"
                     / "appicon-1024.png")
    assert chiikawa_icon.is_file()
    assert (APP / "chiikawa" / "revealer_squircle.png").is_file()

    runner = read(APP / "demo_run.m")
    targets = read(APP / "demo_target.m")
    lease = read(APP / "bulk_session_lease.m")
    for value in (
        "iPhone12,8",
        "24B156",
        "iPhone19,2",
        "iPhone19,4",
        "iPhone18,3",
        "24A446",
        "24A94425",
    ):
        assert value in targets
    assert "RCDemoTargetUnsupported" in runner
    assert "krw_duo_remote_call" in runner
    assert "bulk_session.open" in lease
    view = read(APP / "content_view.swift")
    header = read(APP / "bridging_header.h")
    assert "case downloading = 9" in view
    assert 'return "downloading kernelcache..."' in view
    assert r"Downloading the required kernelcache.\nKeep the app open." in view
    assert "DemoPhaseDownloading = 9" in header
    assert "report(DemoPhaseDownloading)" in runner

    duo = read(APP / "remotecall" / "duo_milestone.m")
    offsets = read(APP / "remotecall" / "offsets_24a94425.h")
    for invariant in (
        "RCPrepareCrossProcessExceptionReply",
        "RCThreadInMachException",
        "no-ptrauth",
        "replaceable_same_boot=1",
        "krw_duo_remote_call",
        "restore=outer-run-loop",
        "24A446 final nested run loop is disabled",
    ):
        assert invariant in duo
    for value in (
        "0xfffffe000b7c8840",
        "0xfffffe000b87f948",
        "0xfffffe000b79c840",
        "0xfffffe000b853618",
        "0xfffffe0007ea1600",
        "KRWDuoRemoteCallTargetIPhone18_3_24A446",
        "offsets.thread_mach_exc_os_reason = 0x3c0;",
        "offsets.thread_mach_exc_type = 0x3c4;",
        "offsets.thread_mach_exc_code = 0x3c8;",
        "offsets.thread_mach_exc_subcode = 0x3d0;",
        "offsets.thread_task_threads = 0x410;",
        "offsets.thread_t_tro = 0x420;",
        "offsets.thread_ipc_active = 0x43b;",
        "offsets.thread_ast = 0x43c;",
        "offsets.thread_mutex_lck_mtx_data = 0x448;",
        "offsets.thread_control_port = 0x458;",
        "offsets.thread_ctid = 0x4f8;",
        "offsets.thread_size = 0x5e0;",
        "offsets.thread_zone_element_size = 0x7e0;",
    ):
        assert value in offsets

    print("PASS")


if __name__ == "__main__":
    main()
