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
    assert "name = Demo;" in project
    assert "DEVELOPMENT_TEAM" not in project
    assert "/Users/" not in project
    assert "../sources/krw" in project
    assert "../sources/kaslr" in project
    assert "kaslr_slide.c in Sources" in project
    assert "kernel_layout.c in Sources" in project
    assert "target.m in Sources" in project
    assert "target_profile" not in project
    assert "device_profiles" not in project
    assert "grabkernel.m in Sources" in project
    assert "libkrw_conformance" not in project
    assert "krw_private.h" in project
    assert "krw_private.m in Sources" in project
    assert "krw_ane_read.m in Sources" in project
    assert "krw_ane_write.m in Sources" in project
    assert "krw_socket.m in Sources" in project
    assert "krw_bulk.m in Sources" in project
    assert "krw_util.m in Sources" in project
    assert (KRW / "krw.m").is_file()
    assert "krw_sdk_compat.h" in project
    assert "krw_sdk_compat.h" in (ROOT.parent / "Terminus.xcodeproj" /
                                  "project.pbxproj").read_text()
    assert (KRW / "krw_sdk_compat.h").is_file()

    # Chiikawa target mirrors every upstream source and all sealed templates,
    # while keeping its own Info.plist, icon catalog and overlay image.
    assert "PRODUCT_BUNDLE_IDENTIFIER = moe.jabberwocky.chiikawa;" in project
    assert "PRODUCT_NAME = Chiikawa;" in project
    assert "name = Chiikawa;" in project
    assert "B20000000000000000000001 /* Chiikawa.app */" in project
    assert "INFOPLIST_FILE = app/chiikawa/Info.plist;" in project
    assert "path = chiikawa;" in project
    assert "B20000000000000000000003 /* Assets.xcassets */" in project
    assert "B20000000000000000000004 /* revealer_squircle.png */" in project
    for source in ("krw.m", "krw_ane_read.m", "krw_ane_write.m", "krw_bulk.m",
                   "krw_socket.m", "kernel_layout.c", "target.m",
                   "grabkernel.m", "content_view.swift"):
        assert project.count(f"/* {source} in Sources */") == 4, source
    for resource in ("Assets.xcassets", "revealer_squircle.png"):
        assert project.count(f"/* {resource} in Resources */") == 4, resource

    chiikawa_dir = APP / "chiikawa"
    chiikawa_plist = read(chiikawa_dir / "Info.plist")
    assert "CFBundleDisplayName" in chiikawa_plist
    assert "<string>Chiikawa</string>" in chiikawa_plist
    assert (chiikawa_dir / "Assets.xcassets" / "AppIcon.appiconset" /
            "appicon-1024.png").is_file()
    assert (chiikawa_dir / "revealer_squircle.png").is_file()

    # All twelve HWX templates are bundled into both Demo and Chiikawa.
    resources = ROOT.parent / "resources"
    for template in (
        "read_template.hwx", "write_max_template.hwx",
        "write_exact6_template.hwx", "zero_template.hwx",
        "read_h12_template.hwx", "zero_h12_template.hwx",
        "zero_h18_template.hwx", "read_h13_template.hwx",
        "read_s6_template.hwx", "read_s9_template.hwx",
        "zero_s6_template.hwx", "zero_s9_template.hwx",
    ):
        assert (resources / template).is_file(), template
        assert project.count(f"/* {template} in Resources */") == 4, template

    view = read(APP / "content_view.swift")
    header = read(APP / "bridging_header.h")
    for marker in ("case downloading = 9", "downloading kernelcache...",
                   "Downloading the required kernelcache.\\nKeep the app open.",
                   "CFBundleDisplayName", "--krw-self-test",
                   "--rc-getpid-only", "--auto-run"):
        assert marker in view, marker
    assert "DemoPhaseDownloading = 9" in header

    runner = read(APP / "demo_run.m")
    targets = read(APP / "demo_target.m")
    lease = read(APP / "bulk_session_lease.m")
    private = read(KRW / "krw_private.m")
    bulk = read(KRW / "krw_bulk.m")
    for value in ("hw.machine", "kern.osversion", "iPhone", "24A", "24B"):
        assert value not in targets
    for value in (
        "RCDemoResolveTarget",
        "RCDemoResolveProcByPID",
        "RCDemoResolveTaskForProc",
        "stack.threadMutexOffset",
        "stack.threadCtidOffset",
    ):
        assert value in targets
    assert "RCDemoResolveTarget" in runner
    assert "krw_duo_remote_call" in runner
    assert "krw_duo_getpid" in runner
    assert "RCGetPIDSelfTestRun" in runner
    assert "--rc-getpid-only" in read(APP / "content_view.swift")
    assert "krw_deinit" in runner
    assert "bulk_session.open" in lease
    assert "bulk ANE session is unavailable" not in private
    assert "selectRuntimePrimitives" in bulk

    duo = read(APP / "remotecall" / "duo_milestone.m")
    legacy = read(APP / "remotecall.m")
    layout = read(APP / "remotecall" / "layout.h")
    for invariant in (
        "RCPrepareCrossProcessExceptionReply",
        "RCThreadInMachException",
        "no-ptrauth",
        "handler=cleared",
        "selected_ports=0",
        "post-handler-clear",
        "krw_duo_remote_call",
        "restore=outer-run-loop",
        "RCFindTROStackSignature",
    ):
        assert invariant in duo
    assert "RCDemoCurrentLayout" in layout
    assert "0xffff" not in layout
    assert "allproc" not in legacy
    assert "RC_LR_AFTER_MTX_LOCK" not in legacy
    assert "rc_find_cpu_ast" in legacy
    assert "arm_thread_state64_set_pc_fptr(callState, callFn)" in legacy
    assert "arm_thread_state64_set_lr_fptr(callState, exitFn)" in legacy
    assert "ptrauth_strip" in legacy
    assert "callMon" not in legacy
    assert "rc_tro_belongs_to_thread" not in legacy
    assert "stack.taskExcGuardOffset" in read(APP / "demo_target.m")
    assert "stack.exceptionActionSize" in read(APP / "demo_target.m")
    assert "threadChain == 0x3f8" not in read(APP / "demo_target.m")
    assert "RCPointerForAccess(\n        descriptor" in targets
    assert "descriptor | UINT64_C(0x00ff000000000000)" not in targets
    assert "krw_uses_socket_carrier" in duo
    assert "krw_kwrite64_exact_noreadback" in read(
        APP / "remotecall" / "duo_worker_io.m")

    for marker in (
        "KASLR downloading exact",
        "KASLR exact-build kernelcache ready",
        "KASLR using cached exact-build kernelcache",
        "KASLR using bundled exact-build kernelcache",
        "KASLR cached kernelcache rejected",
        "KASLR disclosure and target derivation starting",
        "KASLR resolved; preparing kernel access",
        "KASLR and derived target cache accepted",
    ):
        assert marker in runner, marker
    for stale in ("KASLR RESOLVED", "KASLR CACHE HIT"):
        assert stale not in runner, stale

    print("PASS")


if __name__ == "__main__":
    main()
