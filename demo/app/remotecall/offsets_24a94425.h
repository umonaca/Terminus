#ifndef KRW_REMOTECALL_OFFSETS_24A94425_H
#define KRW_REMOTECALL_OFFSETS_24A94425_H

#include <dispatch/dispatch.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/sysctl.h>

/*
 * Exact arm64e.x1 RemoteCall targets: iPhone19,4 / 24A94425, iPhone19,2 /
 * 24A446 and iPhone18,3 / 24A446.
 *
 * The structure table below was checked in the exact full-fileset IDA database
 * for kernelcache.release.iPhone19,4.  The two iPhone19 targets share the
 * same arm64e.x1 structure layout; only their absolute __DATA globals differ,
 * and those are overridden per exact target below.  The V57AP iPhone18,3
 * kernel has the same proc/task/pmap/ipc/uthread layout and the same embedded
 * thread_ro layout, but its struct thread is 8 bytes smaller after the
 * machine-dependent prefix: every thread field from thread_mach_exc_os_reason
 * upward is shifted by -8, while fields through thread_jop_pid stay put.
 * This table is intentionally separate from the older 24B156 preflight
 * layout.
 */
typedef struct {
    uint64_t allproc;
    uint64_t pid_hash_descriptor;
    uint64_t platform_task_policy;

    uint32_t proc_list_next;
    uint32_t proc_ro;
    uint32_t proc_ro_ucred;
    uint32_t proc_pid;
    uint32_t proc_name;
    uint32_t proc_task;
    uint32_t proc_pid_hash_link;
    uint32_t proc_uthlist;
    uint32_t proc_sigacts;
    uint32_t proc_sigmask;
    uint32_t proc_sigignore;
    uint32_t proc_sigcatch;

    uint32_t task_threads;
    uint32_t task_map;
    uint32_t task_itk_space;
    uint32_t task_exc_guard;
    uint32_t task_map_access_flags;
    uint32_t task_shared_region_slide;

    uint32_t vm_map_pmap;

    uint32_t pmap_tte;
    uint32_t pmap_ttep;
    uint32_t pmap_min;
    uint32_t pmap_max;
    uint32_t pmap_pt_attr;

    uint32_t thread_task_threads;
    uint32_t thread_t_tro;
    uint32_t thread_options;
    uint32_t thread_machine_flags;
    uint32_t thread_control_port;
    uint32_t thread_machine_user_state;
    uint32_t thread_machine_kstackptr;
    uint32_t thread_machine_cpu_data;
    uint32_t thread_rop_pid;
    uint32_t thread_jop_pid;
    uint32_t thread_mutex_lck_mtx_data;
    uint32_t thread_ctid;
    uint32_t thread_mach_exc_os_reason;
    uint32_t thread_mach_exc_type;
    uint32_t thread_mach_exc_code;
    uint32_t thread_mach_exc_subcode;
    uint32_t thread_ipc_active;
    uint32_t thread_ast;
    uint32_t thread_size;

    uint32_t cpu_active_thread;
    uint32_t cpu_pending_ast;

    uint32_t uthread_siglist;
    uint32_t uthread_sigmask;
    uint32_t uthread_list;
    uint32_t thread_zone_element_size;

    uint32_t thread_ro_owner;
    uint32_t thread_ro_task;
    uint32_t thread_ro_exc_actions;

    uint32_t arm_kernel_saved_state_sp;

    uint32_t ipc_space_table;
    uint32_t ipc_entry_object;
    uint32_t ipc_entry_size;
    uint32_t ipc_port_kobject;
} KRWDuoRemoteCallOffsets;

static const KRWDuoRemoteCallOffsets kKRWDuoRemoteCallOffsets24A94425 = {
    /* proc_iterate / proc_find. */
    .allproc = 0xfffffe000b7cc840ULL,
    .pid_hash_descriptor = 0xfffffe000b883948ULL,
    /* convert_port_to_task policy gate at 0xfffffe000ac04838. */
    .platform_task_policy = 0xfffffe0007ee4d88ULL,

    .proc_list_next = 0x0,
    /* proc_ucred at 0xfffffe000b12bafc: proc->p_ro is a type-5
     * object, owned by the proc at +0x0, with cr_posix at +0x30. */
    .proc_ro = 0x18,
    .proc_ro_ucred = 0x30,
    .proc_pid = 0x60,
    /* 0xfffffe000b11cdfc / 0xfffffe000b11ce40. */
    .proc_name = 0x56d,
    .proc_task = 0x768,
    .proc_pid_hash_link = 0xa0,
    /* Live tagged-list and two-handler differential probes on this build. */
    .proc_uthlist = 0x90,
    .proc_sigacts = 0x190,
    .proc_sigmask = 0x548,
    .proc_sigignore = 0x54c,
    .proc_sigcatch = 0x550,

    /* Thread insertion at 0xfffffe000ac5cdcc. */
    .task_threads = 0x50,
    /* convert_port_to_map at 0xfffffe000ac05ecc. */
    .task_map = 0x28,
    .task_itk_space = 0x310,
    .task_exc_guard = 0x614,
    .task_map_access_flags = 0x6c8,
    /* task_exc_guard is followed by mach_header_vm_address, the I/O and
     * frozen-cseg queue heads, donates_own_pages, then this cached slide. */
    .task_shared_region_slide = 0x644,

    /* Exact authenticated chain at 0xfffffe000ad322fc:
     * task->map is +0x28 / discriminator 0x5ef8 and map->pmap is
     * +0x58 / discriminator 0x250c. */
    .vm_map_pmap = 0x58,

    /* struct pmap on this SPTM build.  The +0x8 ttep use is visible after
     * map->pmap authentication at 0xfffffe000ace388c. */
    .pmap_tte = 0x0,
    .pmap_ttep = 0x8,
    .pmap_min = 0x10,
    .pmap_max = 0x18,
    .pmap_pt_attr = 0x20,
    .thread_task_threads = 0x418,
    .thread_t_tro = 0x428,
    .thread_options = 0xc8,
    /* machine_thread_state_convert_{to,from}_user at
     * 0xfffffe000ad9a820 / 0xfffffe000ad9a4b0 tests bit 0 here before
     * touching the opaque ARM_THREAD_STATE64 pointer fields. */
    .thread_machine_flags = 0x100,
    /* Type-13 thread control port stored at 0xfffffe000ac03b04. */
    .thread_control_port = 0x460,
    /* machine_thread_set_state loads the authenticated arm_saved_state
     * pointer at 0xfffffe000ad9c9f0 before copying ARM_THREAD_STATE64. */
    .thread_machine_user_state = 0x110,
    /* machine_switch_context at 0xfffffe000ab842c8. */
    .thread_machine_kstackptr = 0x150,
    /* arm64e.x1 machine_switch_context at 0xfffffe000ab842c0 loads the
     * per-thread cpu_data pointer from +0x1b8, then publishes the incoming
     * thread at cpu_data+0x30.  This differs from the older A13 layout. */
    .thread_machine_cpu_data = 0x1b8,
    /* machine_thread_create at 0xfffffe000ad97e10. */
    .thread_rop_pid = 0x1d0,
    .thread_jop_pid = 0x1d8,
    /* thread_set_exception_ports lock at 0xfffffe000ac06f1c. */
    .thread_mutex_lck_mtx_data = 0x450,
    .thread_ctid = 0x500,
    /* guard exception setup at 0xfffffe000ac5e250. */
    .thread_mach_exc_os_reason = 0x3c8,
    .thread_mach_exc_type = 0x3cc,
    .thread_mach_exc_code = 0x3d0,
    .thread_mach_exc_subcode = 0x3d8,
    .thread_ipc_active = 0x443,
    .thread_ast = 0x444,
    /* `threads` zone startup at 0xfffffe000b460288 passes 0x7e8.
     * The live first-thread/first-uthread tagged-pointer delta is 0x5e8. */
    .thread_size = 0x5e8,

    /* Guard AST propagation at 0xfffffe000ac5e2f0 ORs the thread AST into
     * cpu_data.cpu_pending_ast at +0x4c. */
    .cpu_active_thread = 0x30,
    .cpu_pending_ast = 0x4c,

    /* uu_siglist and uu_list are live-probed.  uu_sigmask is the adjacent
     * exact-build layout inferred from the bounded structure sequence and is
     * not used until separately read back and validated. */
    .uthread_siglist = 0xf4,
    .uthread_sigmask = 0xfc,
    .uthread_list = 0x118,
    .thread_zone_element_size = 0x7e8,

    /* get_thread_ro / thread_set_exception_ports. */
    .thread_ro_owner = 0x0,
    .thread_ro_task = 0x28,
    .thread_ro_exc_actions = 0x30,

    .arm_kernel_saved_state_sp = 0x60,

    .ipc_space_table = 0x48,
    .ipc_entry_object = 0x0,
    .ipc_entry_size = 0x18,
    /* convert_port_to_thread at 0xfffffe000ac060bc. */
    .ipc_port_kobject = 0x50,
};

/*
 * The iPhone19,2 / 24A446 kernel has the same arm64e.x1 structure layout as
 * iPhone19,4 / 24A94425.  The corresponding code sites are instruction-for-
 * instruction matches at a -0x4000 VM shift.  Only these two late __DATA
 * globals move; the platform policy pointer remains at the same address.
 *
 * iPhone18,3 / 24A446 is the same XNU build on the V57AP kernelcache
 * (kernel UUID A5A62616-FA9C-337E-9C97-41BB2D427C63), with the same
 * proc/task/pmap/ipc/uthread layout and the same thread_ro layout, but its
 * struct thread tail is 8 bytes smaller.  The shifted thread fields were
 * verified at these exact 18,3 code sites:
 *   thread_mach_exc_os_reason 0x3c0, type 0x3c4, code 0x3c8, subcode 0x3d0
 *                              thread_set_exception_ports 0xfffffe000ac237c4+
 *   thread_task_threads 0x410  thread insertion 0xfffffe000ac22340
 *   thread_t_tro 0x420         get_thread_ro 0xfffffe000ac4b05c..068
 *   thread_ipc_active 0x43b    thread_create 0xfffffe000ac21d0c..d14
 *   thread_ast 0x43c           0xfffffe000ac23884
 *   thread_mutex_lck_mtx_data 0x448  thread_create 0xfffffe000ac21c5c
 *   thread_control_port 0x458  thread_create 0xfffffe000ac21cfc
 *   thread_ctid 0x4f8          0xfffffe000b42bdbc and TPIDR_EL1 sites
 *   thread_size 0x5e0          thread_create 0xfffffe000ac21c14
 *   thread_zone_element_size 0x7e0  threads zone init 0xfffffe000b42bde4
 * Unchanged fields were checked on 18,3 too: thread_options 0xc8 at
 * 0xfffffe000ac26a14, thread_machine_* and thread_jop_pid at thread_create,
 * thread_ro fields at get_thread_ro, and proc_sigacts 0x190 at
 * 0xfffffe000b1050a4.
 *
 * The three absolute 18,3 globals were derived from that exact kernelcache:
 *   allproc               KPF process layout; confirmed by the proc hash
 *                         insert in the same function at 0xfffffe000b0a6290
 *   pid_hash_descriptor   loaded at 0xfffffe000b0f29bc; lookup uses
 *                         link - 0xa0 and reads p_pid at -0x40 (proc + 0x60)
 *   platform_task_policy  convert_port_to_task gate at 0xfffffe000abc9394,
 *                         the same instruction sequence as iPhone19,2's gate
 *                         at 0xfffffe000ac00838
 *
 * Keep these as separate exact targets so no tuple can silently accept a
 * future build.
 */
typedef enum {
    KRWDuoRemoteCallTargetUnsupported = 0,
    KRWDuoRemoteCallTargetIPhone19_4_24A94425,
    KRWDuoRemoteCallTargetIPhone19_2_24A446,
    KRWDuoRemoteCallTargetIPhone18_3_24A446,
} KRWDuoRemoteCallTarget;

static inline int KRWDuoSystemValueEquals(const char *name,
                                          const char *expected)
{
    char value[64] = {0};
    size_t size = sizeof(value);
    if (sysctlbyname(name, value, &size, NULL, 0) != 0 || size == 0 ||
        size > sizeof(value)) {
        return 0;
    }
    value[sizeof(value) - 1] = '\0';
    return strcmp(value, expected) == 0;
}

static inline KRWDuoRemoteCallTarget KRWDuoRemoteCallCurrentTarget(void)
{
    static dispatch_once_t once;
    static KRWDuoRemoteCallTarget target;
    dispatch_once(&once, ^{
        if (KRWDuoSystemValueEquals("hw.machine", "iPhone19,4") &&
            KRWDuoSystemValueEquals("kern.osversion", "24A94425")) {
            target = KRWDuoRemoteCallTargetIPhone19_4_24A94425;
        } else if (KRWDuoSystemValueEquals("hw.machine", "iPhone19,2") &&
                   KRWDuoSystemValueEquals("kern.osversion", "24A446")) {
            target = KRWDuoRemoteCallTargetIPhone19_2_24A446;
        } else if (KRWDuoSystemValueEquals("hw.machine", "iPhone18,3") &&
                   KRWDuoSystemValueEquals("kern.osversion", "24A446")) {
            target = KRWDuoRemoteCallTargetIPhone18_3_24A446;
        } else {
            target = KRWDuoRemoteCallTargetUnsupported;
        }
    });
    return target;
}

static inline int KRWDuoRemoteCallCurrentTargetIs24A446(void)
{
    KRWDuoRemoteCallTarget target = KRWDuoRemoteCallCurrentTarget();
    return target == KRWDuoRemoteCallTargetIPhone19_2_24A446 ||
           target == KRWDuoRemoteCallTargetIPhone18_3_24A446;
}

static inline const KRWDuoRemoteCallOffsets *
KRWDuoRemoteCallOffsetsForCurrentTarget(void)
{
    KRWDuoRemoteCallTarget target = KRWDuoRemoteCallCurrentTarget();
    if (target == KRWDuoRemoteCallTargetIPhone19_4_24A94425) {
        return &kKRWDuoRemoteCallOffsets24A94425;
    }
    if (target == KRWDuoRemoteCallTargetIPhone19_2_24A446) {
        static dispatch_once_t once;
        static KRWDuoRemoteCallOffsets offsets;
        dispatch_once(&once, ^{
            offsets = kKRWDuoRemoteCallOffsets24A94425;
            offsets.allproc = UINT64_C(0xfffffe000b7c8840);
            offsets.pid_hash_descriptor = UINT64_C(0xfffffe000b87f948);
            offsets.platform_task_policy = UINT64_C(0xfffffe0007ee4d88);
        });
        return &offsets;
    }
    if (target == KRWDuoRemoteCallTargetIPhone18_3_24A446) {
        static dispatch_once_t once;
        static KRWDuoRemoteCallOffsets offsets;
        dispatch_once(&once, ^{
            offsets = kKRWDuoRemoteCallOffsets24A94425;
            offsets.allproc = UINT64_C(0xfffffe000b79c840);
            offsets.pid_hash_descriptor = UINT64_C(0xfffffe000b853618);
            offsets.platform_task_policy = UINT64_C(0xfffffe0007ea1600);
            /* V57AP struct thread is 8 bytes smaller from 0x3c0 upward. */
            offsets.thread_mach_exc_os_reason = 0x3c0;
            offsets.thread_mach_exc_type = 0x3c4;
            offsets.thread_mach_exc_code = 0x3c8;
            offsets.thread_mach_exc_subcode = 0x3d0;
            offsets.thread_task_threads = 0x410;
            offsets.thread_t_tro = 0x420;
            offsets.thread_ipc_active = 0x43b;
            offsets.thread_ast = 0x43c;
            offsets.thread_mutex_lck_mtx_data = 0x448;
            offsets.thread_control_port = 0x458;
            offsets.thread_ctid = 0x4f8;
            offsets.thread_size = 0x5e0;
            offsets.thread_zone_element_size = 0x7e0;
        });
        return &offsets;
    }
    return NULL;
}

/* Existing call sites use both address-of and direct-member forms. */
#define kKRWDuoRemoteCallOffsetsCurrent \
    (*KRWDuoRemoteCallOffsetsForCurrentTarget())

#endif
