#ifndef TERMINUS_KRW_SDK_COMPAT_H
#define TERMINUS_KRW_SDK_COMPAT_H

#import <mach/mach.h>
#import <mach/mach_host.h>

// iOS 27 grew HOST_VM_INFO64 to 0x68 integer words (0x1a0 bytes). Older
// iPhoneOS SDK headers still describe the shorter layout, so mirror the
// running ABI when building against an SDK older than iOS 27.
#if defined(__IPHONE_OS_VERSION_MAX_ALLOWED) && __IPHONE_OS_VERSION_MAX_ALLOWED < 270000
#undef HOST_VM_INFO64_COUNT
#define HOST_VM_INFO64_COUNT 0x68
typedef struct {
    uint32_t words[0x68];
} KRWHostVMStatistics64Data;
#define vm_statistics64_data_t KRWHostVMStatistics64Data
#endif

#endif
