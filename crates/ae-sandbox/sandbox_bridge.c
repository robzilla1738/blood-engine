// C shim for the opt-in Linux kernel sandbox enforcement in `ae-sandbox`.
//
// The Rust reference and the portable Blood API apply macOS Seatbelt through
// `sandbox_init`. Blood has no `unsafe`, so the Linux-only kernel calls live
// here behind two safe C ABI entry points:
//
//   int32_t ae_sandbox_linux_seccomp_apply(int32_t filter_kind);
//   int32_t ae_sandbox_linux_landlock_apply(
//       int32_t scope, const uint8_t *path_blob, size_t path_blob_len);
//
// Both return 0 on success and -1 on failure with `errno` set to the failing
// kernel/libc error (`ENOSYS` / `EOPNOTSUPP` when the host is not Linux or the
// kernel lacks the facility, `EINVAL` for malformed policy input). The Blood
// side maps those errors into typed `LinuxSandboxError` values.
//
// On non-Linux builds both entry points are stubs that set `errno = ENOSYS`
// and return -1; no seccomp or Landlock symbol is referenced there.
//
// Policy code mapping (mirrored by `linux_bridge.blood`):
//   filter_kind 0 = Strict          deny Network + Exec + KernelAttack syscalls
//   filter_kind 1 = NetworkBroker   allow sockets; deny Exec + KernelAttack
//   filter_kind 2 = DisplayBroker   AF_UNIX sockets only; deny Exec + KernelAttack
//   scope 0       = NoFilesystem    handled FS rights with no allow rules
//   scope 1       = PartitionReadWrite  handled FS rights on given directories
//
// Seccomp context: the filter is installed with
// `prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &prog)` after
// `prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0)`. It checks the audit arch, blocks
// the x32 syscall range on x86_64, denies forbidden syscall categories with
// `SECCOMP_RET_ERRNO | EPERM`, and returns `SECCOMP_RET_ALLOW` for the
// baseline runtime syscalls needed after startup (read/write/close on the
// inherited IPC fd, mmap/munmap/brk/mprotect, futex, signals, clocks, timers,
// poll/epoll, recvmsg/sendmsg on existing descriptors, and all other
// non-categorised syscalls). The filter is a deny-list so it does not depend
// on an exhaustive, arch-specific allow-list that would break the runtime.
//
// Landlock context: the flags/constants below are defined locally with
// `<linux/landlock.h>` used only when available, and the three Landlock
// syscalls use `<sys/syscall.h>` numbers with raw 444/445/446 fallbacks for
// x86_64 and aarch64. The ABI version is probed with
// `landlock_create_ruleset(NULL, 0, LANDLOCK_CREATE_RULESET_VERSION)` so older
// kernels fail cleanly with `ENOSYS` / `EOPNOTSUPP` instead of `EINVAL`, and
// the handled access mask is trimmed to the running kernel's ABI. No filesystem
// rules are installed for `NoFilesystem`; `PartitionReadWrite` adds one
// PATH_BENEATH rule per NUL-separated directory in `path_blob`, granting
// read/write/metadata rights while keeping execute, device-node, socket-node
// creation, and device ioctl rights outside the partition allow mask.

#if defined(__linux__)
#define _GNU_SOURCE
#endif

#include <errno.h>
#include <stddef.h>
#include <stdint.h>

#if defined(__linux__)

#include <fcntl.h>
#include <linux/audit.h>
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <unistd.h>

#if defined(__has_include)
#if __has_include(<linux/landlock.h>)
#include <linux/landlock.h>
#define AE_SANDBOX_HAVE_LANDLOCK_HEADER 1
#endif
#endif

// Landlock UAPI constants, mirrored only when the host headers predate them.
#ifndef LANDLOCK_ACCESS_FS_EXECUTE
#define LANDLOCK_ACCESS_FS_EXECUTE (1ULL << 0)
#endif
#ifndef LANDLOCK_ACCESS_FS_WRITE_FILE
#define LANDLOCK_ACCESS_FS_WRITE_FILE (1ULL << 1)
#endif
#ifndef LANDLOCK_ACCESS_FS_READ_FILE
#define LANDLOCK_ACCESS_FS_READ_FILE (1ULL << 2)
#endif
#ifndef LANDLOCK_ACCESS_FS_READ_DIR
#define LANDLOCK_ACCESS_FS_READ_DIR (1ULL << 3)
#endif
#ifndef LANDLOCK_ACCESS_FS_REMOVE_DIR
#define LANDLOCK_ACCESS_FS_REMOVE_DIR (1ULL << 4)
#endif
#ifndef LANDLOCK_ACCESS_FS_REMOVE_FILE
#define LANDLOCK_ACCESS_FS_REMOVE_FILE (1ULL << 5)
#endif
#ifndef LANDLOCK_ACCESS_FS_MAKE_CHAR
#define LANDLOCK_ACCESS_FS_MAKE_CHAR (1ULL << 6)
#endif
#ifndef LANDLOCK_ACCESS_FS_MAKE_DIR
#define LANDLOCK_ACCESS_FS_MAKE_DIR (1ULL << 7)
#endif
#ifndef LANDLOCK_ACCESS_FS_MAKE_REG
#define LANDLOCK_ACCESS_FS_MAKE_REG (1ULL << 8)
#endif
#ifndef LANDLOCK_ACCESS_FS_MAKE_SOCK
#define LANDLOCK_ACCESS_FS_MAKE_SOCK (1ULL << 9)
#endif
#ifndef LANDLOCK_ACCESS_FS_MAKE_FIFO
#define LANDLOCK_ACCESS_FS_MAKE_FIFO (1ULL << 10)
#endif
#ifndef LANDLOCK_ACCESS_FS_MAKE_BLOCK
#define LANDLOCK_ACCESS_FS_MAKE_BLOCK (1ULL << 11)
#endif
#ifndef LANDLOCK_ACCESS_FS_MAKE_SYM
#define LANDLOCK_ACCESS_FS_MAKE_SYM (1ULL << 12)
#endif
#ifndef LANDLOCK_ACCESS_FS_REFER
#define LANDLOCK_ACCESS_FS_REFER (1ULL << 13)
#endif
#ifndef LANDLOCK_ACCESS_FS_TRUNCATE
#define LANDLOCK_ACCESS_FS_TRUNCATE (1ULL << 14)
#endif
#ifndef LANDLOCK_ACCESS_FS_IOCTL_DEV
#define LANDLOCK_ACCESS_FS_IOCTL_DEV (1ULL << 15)
#endif

#ifndef O_PATH
#define O_PATH 010000000
#endif
#ifndef O_CLOEXEC
#define O_CLOEXEC 02000000
#endif

#define AE_SANDBOX_FILTER_STRICT 0
#define AE_SANDBOX_FILTER_NETWORK_BROKER 1
#define AE_SANDBOX_FILTER_DISPLAY_BROKER 2

#define AE_SANDBOX_SCOPE_NO_FILESYSTEM 0
#define AE_SANDBOX_SCOPE_PARTITION_READ_WRITE 1

#define AE_SANDBOX_LANDLOCK_RULE_PATH_BENEATH 1
#define AE_SANDBOX_LANDLOCK_CREATE_RULESET_VERSION (1U << 0)

// The kernel copies at least `handled_access_fs`; keeping the minimal 8-byte
// attribute lets newer kernels zero-extend the remaining fields.
struct AeSandboxLandlockRulesetAttr {
    uint64_t handled_access_fs;
};

// Matches the packed UAPI `struct landlock_path_beneath_attr`.
struct AeSandboxLandlockPathBeneathAttr {
    uint64_t allowed_access;
    int32_t parent_fd;
} __attribute__((packed));

#if defined(__x86_64__)
#define AE_SANDBOX_AUDIT_ARCH AUDIT_ARCH_X86_64
#define AE_SANDBOX_HAVE_AUDIT_ARCH 1
#define AE_SANDBOX_X32_SYSCALL_BIT 0x40000000U
#elif defined(__aarch64__)
#define AE_SANDBOX_AUDIT_ARCH AUDIT_ARCH_AARCH64
#define AE_SANDBOX_HAVE_AUDIT_ARCH 1
#endif

static long ae_sandbox_landlock_create_ruleset(
    const void *attr,
    size_t size,
    uint32_t flags
) {
#if defined(__NR_landlock_create_ruleset)
    return syscall(__NR_landlock_create_ruleset, attr, size, flags);
#elif defined(__x86_64__) || defined(__aarch64__)
    return syscall(444, attr, size, flags);
#else
    (void)attr;
    (void)size;
    (void)flags;
    errno = ENOSYS;
    return -1;
#endif
}

static long ae_sandbox_landlock_add_rule(
    int ruleset_fd,
    int32_t rule_type,
    const void *rule_attr,
    uint32_t flags
) {
#if defined(__NR_landlock_add_rule)
    return syscall(__NR_landlock_add_rule, ruleset_fd, rule_type, rule_attr, flags);
#elif defined(__x86_64__) || defined(__aarch64__)
    return syscall(445, ruleset_fd, rule_type, rule_attr, flags);
#else
    (void)ruleset_fd;
    (void)rule_type;
    (void)rule_attr;
    (void)flags;
    errno = ENOSYS;
    return -1;
#endif
}

static long ae_sandbox_landlock_restrict_self(int ruleset_fd, uint32_t flags) {
#if defined(__NR_landlock_restrict_self)
    return syscall(__NR_landlock_restrict_self, ruleset_fd, flags);
#elif defined(__x86_64__) || defined(__aarch64__)
    return syscall(446, ruleset_fd, flags);
#else
    (void)ruleset_fd;
    (void)flags;
    errno = ENOSYS;
    return -1;
#endif
}

static int ae_sandbox_landlock_abi_version(void) {
    long rc = ae_sandbox_landlock_create_ruleset(
        NULL,
        0,
        AE_SANDBOX_LANDLOCK_CREATE_RULESET_VERSION
    );
    if (rc < 0) {
        return -1;
    }
    if (rc < 1) {
        errno = ENOSYS;
        return -1;
    }
    return (int)rc;
}

static uint64_t ae_sandbox_landlock_fs_mask(int abi) {
    uint64_t mask = LANDLOCK_ACCESS_FS_EXECUTE | LANDLOCK_ACCESS_FS_WRITE_FILE
        | LANDLOCK_ACCESS_FS_READ_FILE | LANDLOCK_ACCESS_FS_READ_DIR
        | LANDLOCK_ACCESS_FS_REMOVE_DIR | LANDLOCK_ACCESS_FS_REMOVE_FILE
        | LANDLOCK_ACCESS_FS_MAKE_CHAR | LANDLOCK_ACCESS_FS_MAKE_DIR
        | LANDLOCK_ACCESS_FS_MAKE_REG | LANDLOCK_ACCESS_FS_MAKE_SOCK
        | LANDLOCK_ACCESS_FS_MAKE_FIFO | LANDLOCK_ACCESS_FS_MAKE_BLOCK
        | LANDLOCK_ACCESS_FS_MAKE_SYM;
    if (abi >= 2) {
        mask |= LANDLOCK_ACCESS_FS_REFER;
    }
    if (abi >= 3) {
        mask |= LANDLOCK_ACCESS_FS_TRUNCATE;
    }
    if (abi >= 5) {
        mask |= LANDLOCK_ACCESS_FS_IOCTL_DEV;
    }
    return mask;
}

static int ae_sandbox_landlock_add_path_rules(
    int ruleset_fd,
    uint64_t allowed_access,
    const uint8_t *path_blob,
    size_t path_blob_len
) {
    if (path_blob_len == 0) {
        return 0;
    }
    if (path_blob == NULL) {
        errno = EINVAL;
        return -1;
    }
    size_t start = 0;
    for (size_t i = 0; i < path_blob_len; i += 1) {
        if (path_blob[i] != 0) {
            continue;
        }
        if (i == start) {
            // Reject empty path entries such as a stray NUL separator.
            errno = EINVAL;
            return -1;
        }
        const char *path = (const char *)(path_blob + start);
        int path_fd = open(path, O_PATH | O_CLOEXEC);
        if (path_fd < 0) {
            return -1;
        }
        struct AeSandboxLandlockPathBeneathAttr rule;
        rule.allowed_access = allowed_access;
        rule.parent_fd = path_fd;
        long rc = ae_sandbox_landlock_add_rule(
            ruleset_fd,
            AE_SANDBOX_LANDLOCK_RULE_PATH_BENEATH,
            &rule,
            0
        );
        int saved_errno = errno;
        (void)close(path_fd);
        if (rc != 0) {
            errno = saved_errno;
            return -1;
        }
        start = i + 1;
    }
    if (start != path_blob_len) {
        // Every path must be NUL-terminated.
        errno = EINVAL;
        return -1;
    }
    return 0;
}

int32_t ae_sandbox_linux_landlock_apply(
    int32_t scope,
    const uint8_t *path_blob,
    size_t path_blob_len
) {
    if (scope != AE_SANDBOX_SCOPE_NO_FILESYSTEM
        && scope != AE_SANDBOX_SCOPE_PARTITION_READ_WRITE) {
        errno = EINVAL;
        return -1;
    }
    if (path_blob == NULL && path_blob_len != 0) {
        errno = EINVAL;
        return -1;
    }
    if (scope == AE_SANDBOX_SCOPE_NO_FILESYSTEM && path_blob_len != 0) {
        errno = EINVAL;
        return -1;
    }
    int abi = ae_sandbox_landlock_abi_version();
    if (abi < 0) {
        return -1;
    }
    uint64_t handled = ae_sandbox_landlock_fs_mask(abi);
    if (handled == 0) {
        errno = ENOSYS;
        return -1;
    }
    if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0) {
        return -1;
    }
    struct AeSandboxLandlockRulesetAttr attr;
    memset(&attr, 0, sizeof(attr));
    attr.handled_access_fs = handled;
    long ruleset_rc = ae_sandbox_landlock_create_ruleset(&attr, sizeof(attr), 0);
    if (ruleset_rc < 0) {
        return -1;
    }
    int ruleset_fd = (int)ruleset_rc;
    int result = 0;
    int saved_errno = 0;
    if (scope == AE_SANDBOX_SCOPE_PARTITION_READ_WRITE && path_blob_len > 0) {
        uint64_t allowed = handled & ~(LANDLOCK_ACCESS_FS_EXECUTE
            | LANDLOCK_ACCESS_FS_MAKE_CHAR | LANDLOCK_ACCESS_FS_MAKE_BLOCK
            | LANDLOCK_ACCESS_FS_MAKE_SOCK | LANDLOCK_ACCESS_FS_IOCTL_DEV);
        if (ae_sandbox_landlock_add_path_rules(
                ruleset_fd,
                allowed,
                path_blob,
                path_blob_len
            ) != 0) {
            result = -1;
            saved_errno = errno;
        }
    }
    if (result == 0 && ae_sandbox_landlock_restrict_self(ruleset_fd, 0) != 0) {
        result = -1;
        saved_errno = errno;
    }
    (void)close(ruleset_fd);
    if (result != 0) {
        errno = saved_errno;
        return -1;
    }
    return 0;
}

#define AE_SANDBOX_BPF_MAX_INSNS 192

struct AeSandboxBpfProgram {
    struct sock_filter insns[AE_SANDBOX_BPF_MAX_INSNS];
    size_t len;
};

#if defined(AE_SANDBOX_HAVE_AUDIT_ARCH)

static int ae_sandbox_bpf_emit(
    struct AeSandboxBpfProgram *program,
    uint16_t code,
    uint8_t jt,
    uint8_t jf,
    uint32_t k
) {
    if (program->len >= AE_SANDBOX_BPF_MAX_INSNS) {
        errno = E2BIG;
        return -1;
    }
    struct sock_filter insn;
    insn.code = code;
    insn.jt = jt;
    insn.jf = jf;
    insn.k = k;
    program->insns[program->len] = insn;
    program->len += 1;
    return 0;
}

static int ae_sandbox_bpf_deny_errno(
    struct AeSandboxBpfProgram *program,
    uint32_t syscall_nr
) {
    if (ae_sandbox_bpf_emit(
            program,
            BPF_JMP | BPF_JEQ | BPF_K,
            0,
            1,
            syscall_nr
        ) != 0) {
        return -1;
    }
    return ae_sandbox_bpf_emit(
        program,
        BPF_RET | BPF_K,
        0,
        0,
        SECCOMP_RET_ERRNO | (uint32_t)EPERM
    );
}

// DisplayBroker may only create/connect AF_UNIX sockets. The socket domain is
// the low 32-bit word of args[0] on the little-endian checked audit arches.
static int ae_sandbox_bpf_unix_socket_only(
    struct AeSandboxBpfProgram *program,
    uint32_t syscall_nr
) {
    if (ae_sandbox_bpf_emit(
            program,
            BPF_JMP | BPF_JEQ | BPF_K,
            0,
            4,
            syscall_nr
        ) != 0) {
        return -1;
    }
    if (ae_sandbox_bpf_emit(
            program,
            BPF_LD | BPF_W | BPF_ABS,
            0,
            0,
            (uint32_t)offsetof(struct seccomp_data, args[0])
        ) != 0) {
        return -1;
    }
    if (ae_sandbox_bpf_emit(
            program,
            BPF_JMP | BPF_JEQ | BPF_K,
            0,
            1,
            (uint32_t)AF_UNIX
        ) != 0) {
        return -1;
    }
    if (ae_sandbox_bpf_emit(
            program,
            BPF_RET | BPF_K,
            0,
            0,
            SECCOMP_RET_ALLOW
        ) != 0) {
        return -1;
    }
    return ae_sandbox_bpf_emit(
        program,
        BPF_RET | BPF_K,
        0,
        0,
        SECCOMP_RET_ERRNO | (uint32_t)EPERM
    );
}

static int ae_sandbox_bpf_network_category(
    struct AeSandboxBpfProgram *program,
    int unix_sockets_only
) {
#ifdef SYS_socket
    if (unix_sockets_only) {
        if (ae_sandbox_bpf_unix_socket_only(program, (uint32_t)SYS_socket) != 0) {
            return -1;
        }
    } else if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_socket) != 0) {
        return -1;
    }
#else
    (void)unix_sockets_only;
#endif
#ifdef SYS_socketpair
    if (unix_sockets_only) {
        if (ae_sandbox_bpf_unix_socket_only(program, (uint32_t)SYS_socketpair) != 0) {
            return -1;
        }
    } else if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_socketpair) != 0) {
        return -1;
    }
#endif
    if (!unix_sockets_only) {
#ifdef SYS_connect
        if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_connect) != 0) {
            return -1;
        }
#endif
#ifdef SYS_bind
        if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_bind) != 0) {
            return -1;
        }
#endif
#ifdef SYS_listen
        if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_listen) != 0) {
            return -1;
        }
#endif
#ifdef SYS_accept
        if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_accept) != 0) {
            return -1;
        }
#endif
#ifdef SYS_accept4
        if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_accept4) != 0) {
            return -1;
        }
#endif
    }
    return 0;
}

// Exec category: no post-sandbox program replacement.
static int ae_sandbox_bpf_exec_category(struct AeSandboxBpfProgram *program) {
    (void)program;
#ifdef SYS_execve
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_execve) != 0) {
        return -1;
    }
#endif
#ifdef SYS_execveat
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_execveat) != 0) {
        return -1;
    }
#endif
    return 0;
}

// Kernel attack-surface category: privileged, cross-process, kernel-module,
// namespace-escape, keyring, BPF, and async-io entry points a sandboxed child
// never needs. List guarded per syscall so arch-specific gaps are harmless.
static int ae_sandbox_bpf_kernel_category(struct AeSandboxBpfProgram *program) {
    (void)program;
#ifdef SYS_ptrace
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_ptrace) != 0) {
        return -1;
    }
#endif
#ifdef SYS_process_vm_readv
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_process_vm_readv) != 0) {
        return -1;
    }
#endif
#ifdef SYS_process_vm_writev
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_process_vm_writev) != 0) {
        return -1;
    }
#endif
#ifdef SYS_bpf
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_bpf) != 0) {
        return -1;
    }
#endif
#ifdef SYS_perf_event_open
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_perf_event_open) != 0) {
        return -1;
    }
#endif
#ifdef SYS_kexec_load
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_kexec_load) != 0) {
        return -1;
    }
#endif
#ifdef SYS_kexec_file_load
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_kexec_file_load) != 0) {
        return -1;
    }
#endif
#ifdef SYS_init_module
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_init_module) != 0) {
        return -1;
    }
#endif
#ifdef SYS_finit_module
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_finit_module) != 0) {
        return -1;
    }
#endif
#ifdef SYS_delete_module
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_delete_module) != 0) {
        return -1;
    }
#endif
#ifdef SYS_reboot
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_reboot) != 0) {
        return -1;
    }
#endif
#ifdef SYS_swapon
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_swapon) != 0) {
        return -1;
    }
#endif
#ifdef SYS_swapoff
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_swapoff) != 0) {
        return -1;
    }
#endif
#ifdef SYS_mount
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_mount) != 0) {
        return -1;
    }
#endif
#ifdef SYS_umount2
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_umount2) != 0) {
        return -1;
    }
#endif
#ifdef SYS_pivot_root
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_pivot_root) != 0) {
        return -1;
    }
#endif
#ifdef SYS_chroot
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_chroot) != 0) {
        return -1;
    }
#endif
#ifdef SYS_setns
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_setns) != 0) {
        return -1;
    }
#endif
#ifdef SYS_unshare
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_unshare) != 0) {
        return -1;
    }
#endif
#ifdef SYS_keyctl
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_keyctl) != 0) {
        return -1;
    }
#endif
#ifdef SYS_add_key
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_add_key) != 0) {
        return -1;
    }
#endif
#ifdef SYS_request_key
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_request_key) != 0) {
        return -1;
    }
#endif
#ifdef SYS_userfaultfd
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_userfaultfd) != 0) {
        return -1;
    }
#endif
#ifdef SYS_io_uring_setup
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_io_uring_setup) != 0) {
        return -1;
    }
#endif
#ifdef SYS_io_uring_enter
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_io_uring_enter) != 0) {
        return -1;
    }
#endif
#ifdef SYS_io_uring_register
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_io_uring_register) != 0) {
        return -1;
    }
#endif
#ifdef SYS_open_by_handle_at
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_open_by_handle_at) != 0) {
        return -1;
    }
#endif
#ifdef SYS_name_to_handle_at
    if (ae_sandbox_bpf_deny_errno(program, (uint32_t)SYS_name_to_handle_at) != 0) {
        return -1;
    }
#endif
    return 0;
}

static int ae_sandbox_build_seccomp_program(
    int32_t filter_kind,
    struct AeSandboxBpfProgram *program
) {
    program->len = 0;
    if (ae_sandbox_bpf_emit(
            program,
            BPF_LD | BPF_W | BPF_ABS,
            0,
            0,
            (uint32_t)offsetof(struct seccomp_data, arch)
        ) != 0) {
        return -1;
    }
    if (ae_sandbox_bpf_emit(
            program,
            BPF_JMP | BPF_JEQ | BPF_K,
            1,
            0,
            (uint32_t)AE_SANDBOX_AUDIT_ARCH
        ) != 0) {
        return -1;
    }
    if (ae_sandbox_bpf_emit(
            program,
            BPF_RET | BPF_K,
            0,
            0,
            SECCOMP_RET_ERRNO | (uint32_t)EPERM
        ) != 0) {
        return -1;
    }
    if (ae_sandbox_bpf_emit(
            program,
            BPF_LD | BPF_W | BPF_ABS,
            0,
            0,
            (uint32_t)offsetof(struct seccomp_data, nr)
        ) != 0) {
        return -1;
    }
#if defined(AE_SANDBOX_X32_SYSCALL_BIT)
    if (ae_sandbox_bpf_emit(
            program,
            BPF_JMP | BPF_JGE | BPF_K,
            0,
            1,
            AE_SANDBOX_X32_SYSCALL_BIT
        ) != 0) {
        return -1;
    }
    if (ae_sandbox_bpf_emit(
            program,
            BPF_RET | BPF_K,
            0,
            0,
            SECCOMP_RET_ERRNO | (uint32_t)EPERM
        ) != 0) {
        return -1;
    }
#endif
    switch (filter_kind) {
    case AE_SANDBOX_FILTER_STRICT:
        if (ae_sandbox_bpf_network_category(program, 0) != 0) {
            return -1;
        }
        break;
    case AE_SANDBOX_FILTER_NETWORK_BROKER:
        break;
    case AE_SANDBOX_FILTER_DISPLAY_BROKER:
        if (ae_sandbox_bpf_network_category(program, 1) != 0) {
            return -1;
        }
        break;
    default:
        errno = EINVAL;
        return -1;
    }
    if (ae_sandbox_bpf_exec_category(program) != 0) {
        return -1;
    }
    if (ae_sandbox_bpf_kernel_category(program) != 0) {
        return -1;
    }
    return ae_sandbox_bpf_emit(program, BPF_RET | BPF_K, 0, 0, SECCOMP_RET_ALLOW);
}

#else

static int ae_sandbox_build_seccomp_program(
    int32_t filter_kind,
    struct AeSandboxBpfProgram *program
) {
    (void)filter_kind;
    (void)program;
    errno = ENOSYS;
    return -1;
}

#endif

int32_t ae_sandbox_linux_seccomp_apply(int32_t filter_kind) {
    struct AeSandboxBpfProgram program;
    if (ae_sandbox_build_seccomp_program(filter_kind, &program) != 0) {
        return -1;
    }
    if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0) {
        return -1;
    }
    struct sock_fprog fprog;
    memset(&fprog, 0, sizeof(fprog));
    fprog.len = (unsigned short)program.len;
    fprog.filter = program.insns;
    if (prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &fprog) != 0) {
        return -1;
    }
    return 0;
}

#else

// Non-Linux builds: the bridge is compiled as a safe stub so macOS/Windows
// binaries link without referencing any seccomp or Landlock symbols.

int32_t ae_sandbox_linux_seccomp_apply(int32_t filter_kind) {
    (void)filter_kind;
    errno = ENOSYS;
    return -1;
}

int32_t ae_sandbox_linux_landlock_apply(
    int32_t scope,
    const uint8_t *path_blob,
    size_t path_blob_len
) {
    (void)scope;
    (void)path_blob;
    (void)path_blob_len;
    errno = ENOSYS;
    return -1;
}

#endif
