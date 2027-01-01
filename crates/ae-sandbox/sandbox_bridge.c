// C shim for `ae-sandbox`.
//
// Blood has no `unsafe`; every OS sandbox call lives here behind safe C ABI
// entry points:
//
//   int32_t ae_sandbox_macos_apply_profile(
//       const uint8_t *profile, size_t profile_len,
//       uint8_t *error_buf, size_t error_len);
//   int32_t ae_sandbox_linux_seccomp_apply(int32_t filter_kind);
//   int32_t ae_sandbox_linux_landlock_apply(
//       int32_t scope, const uint8_t *path_blob, size_t path_blob_len);
//   int32_t ae_sandbox_linux_namespaces_apply(int32_t namespace_mask);
//   int32_t ae_sandbox_linux_harden_self(void);
//   int32_t ae_sandbox_check_fork_blocked(void);
//   int32_t ae_sandbox_check_ptrace_blocked(void);
//   int32_t ae_sandbox_check_dynamic_code_blocked(void);
//   int32_t ae_sandbox_check_mach_lookup_blocked(void);
//   int32_t ae_sandbox_check_posix_shm_blocked(void);
//   int32_t ae_sandbox_guard_fd(int32_t fd, uint64_t guard_id, uint32_t flags);
//
// Policy code mapping (mirrored by `linux_bridge.blood`):
//   filter_kind 0 = Strict          allowlist baseline only
//   filter_kind 1 = NetworkBroker   baseline + outbound socket syscalls
//   filter_kind 2 = DisplayBroker   baseline + AF_UNIX-only socket syscalls
//   scope 0       = NoFilesystem    handled FS rights with no allow rules
//   scope 1       = PartitionReadWrite  handled FS rights on given directories
//
// The Linux seccomp program is the allowlist filter from the Rust reference
// (`crates/ae-sandbox/src/linux/seccomp.rs`): architecture check, PROT_EXEC
// mmap/mprotect denial, clone3 -> ENOSYS with clone limited to in-process
// threads, AF_UNIX-only display sockets, explicit EACCES filesystem denials,
// explicit EPERM network/process denials, sorted allowlist, and
// SECCOMP_RET_KILL_PROCESS for anything unlisted.

#if defined(__linux__)
#define _GNU_SOURCE
#elif defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__APPLE__)

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

#include <fcntl.h>
#include <mach/mach.h>
#include <sandbox.h>
#include <servers/bootstrap.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <unistd.h>

int32_t ae_sandbox_macos_apply_profile(
    const uint8_t *profile,
    size_t profile_len,
    uint8_t *error_buf,
    size_t error_len
) {
    if (error_buf != NULL && error_len > 0) {
        error_buf[0] = 0;
    }
    if (profile == NULL) {
        if (error_buf != NULL && error_len > 0) {
            snprintf((char *)error_buf, error_len, "%s", "missing Seatbelt profile");
        }
        return 1;
    }
    if (memchr(profile, 0, profile_len) != NULL) {
        if (error_buf != NULL && error_len > 0) {
            snprintf((char *)error_buf, error_len, "%s", "interior NUL in Seatbelt profile");
        }
        return 1;
    }
    char *text = (char *)malloc(profile_len + 1);
    if (text == NULL) {
        if (error_buf != NULL && error_len > 0) {
            snprintf((char *)error_buf, error_len, "%s", "out of memory copying Seatbelt profile");
        }
        return 1;
    }
    memcpy(text, profile, profile_len);
    text[profile_len] = 0;
    char *error_ptr = NULL;
    int rc = sandbox_init(text, 0, &error_ptr);
    free(text);
    if (rc == 0) {
        return 0;
    }
    if (error_buf != NULL && error_len > 0) {
        if (error_ptr != NULL) {
            snprintf((char *)error_buf, error_len, "%s", error_ptr);
        } else {
            snprintf((char *)error_buf, error_len, "sandbox_init returned %d", rc);
        }
    }
    if (error_ptr != NULL) {
        sandbox_free_error(error_ptr);
    }
    return 1;
}

int32_t ae_sandbox_check_fork_blocked(void) {
    pid_t pid = fork();
    if (pid == 0) {
        _exit(0);
    }
    if (pid < 0) {
        int err = errno;
        return (err == EPERM || err == EACCES) ? 1 : 0;
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
    }
    return 0;
}

int32_t ae_sandbox_check_ptrace_blocked(void) {
    int rc = ptrace(PT_ATTACHEXC, getppid(), NULL, 0);
    if (rc < 0) {
        int err = errno;
        return (err == EPERM || err == EACCES) ? 1 : 0;
    }
    return 0;
}

int32_t ae_sandbox_check_dynamic_code_blocked(void) {
    void *ptr = mmap(
        NULL,
        4096,
        PROT_READ | PROT_WRITE | PROT_EXEC,
        MAP_PRIVATE | MAP_ANON,
        -1,
        0
    );
    if (ptr == MAP_FAILED) {
        int err = errno;
        return (err == EPERM || err == EACCES || err == EINVAL) ? 1 : 0;
    }
    (void)munmap(ptr, 4096);
    return 0;
}

int32_t ae_sandbox_check_mach_lookup_blocked(void) {
    static const char *const forbidden[] = {
        "com.apple.windowserver.active",
        "com.apple.pasteboard.1",
        "com.apple.coreservices.launchservicesd",
        "com.apple.SecurityServer",
        "com.apple.distributed_notifications@Uv3",
        "com.apple.audio.coreaudiod",
    };
    for (size_t i = 0; i < sizeof(forbidden) / sizeof(forbidden[0]); i += 1) {
        mach_port_t port = MACH_PORT_NULL;
        kern_return_t kr = bootstrap_look_up(bootstrap_port, forbidden[i], &port);
        if (kr == KERN_SUCCESS && port != MACH_PORT_NULL) {
            (void)mach_port_deallocate(mach_task_self(), port);
            return 0;
        }
    }
    return 1;
}

int32_t ae_sandbox_check_posix_shm_blocked(void) {
    char name[64];
    snprintf(name, sizeof(name), "/ae-sb-chk-%ld", (long)getpid());
    int fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, 0600);
    if (fd >= 0) {
        (void)shm_unlink(name);
        (void)close(fd);
        return 0;
    }
    int err = errno;
    return (err == EPERM || err == EACCES) ? 1 : 0;
}

extern int change_fdguard_np(
    int fd,
    const uint64_t *guard,
    unsigned int guardflags,
    const uint64_t *nguard,
    unsigned int nguardflags,
    int *fdflagsp
);

int32_t ae_sandbox_guard_fd(
    int32_t fd,
    uint64_t guard_id,
    uint32_t flags
) {
    uint64_t guard = guard_id;
    if (change_fdguard_np(fd, NULL, 0, &guard, flags, NULL) != 0) {
        return errno ? -errno : -1;
    }
    return 0;
}

int32_t ae_sandbox_linux_seccomp_apply(int32_t filter_kind, int32_t allow_fs) {
    (void)filter_kind;
    (void)allow_fs;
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

int32_t ae_sandbox_linux_namespaces_apply(int32_t namespace_mask) {
    (void)namespace_mask;
    errno = ENOSYS;
    return -1;
}

int32_t ae_sandbox_linux_harden_self(void) {
    errno = ENOSYS;
    return -1;
}

#pragma GCC diagnostic pop

#elif defined(__linux__)

#include <fcntl.h>
#include <linux/audit.h>
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <sched.h>
#include <signal.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/ptrace.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#if defined(__has_include)
#if __has_include(<linux/landlock.h>)
#include <linux/landlock.h>
#define AE_SANDBOX_HAVE_LANDLOCK_HEADER 1
#endif
#endif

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

struct AeSandboxLandlockRulesetAttr {
    uint64_t handled_access_fs;
};

struct AeSandboxLandlockPathBeneathAttr {
    uint64_t allowed_access;
    int32_t parent_fd;
} __attribute__((packed));

#if defined(__x86_64__)
#define AE_SANDBOX_AUDIT_ARCH AUDIT_ARCH_X86_64
#define AE_SANDBOX_HAVE_AUDIT_ARCH 1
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

static uint64_t ae_sandbox_landlock_rw_dir_access(int abi) {
    uint64_t access = LANDLOCK_ACCESS_FS_READ_FILE | LANDLOCK_ACCESS_FS_WRITE_FILE
        | LANDLOCK_ACCESS_FS_READ_DIR | LANDLOCK_ACCESS_FS_REMOVE_FILE
        | LANDLOCK_ACCESS_FS_REMOVE_DIR | LANDLOCK_ACCESS_FS_MAKE_DIR
        | LANDLOCK_ACCESS_FS_MAKE_REG;
    if (abi >= 2) {
        access |= LANDLOCK_ACCESS_FS_REFER;
    }
    if (abi >= 3) {
        access |= LANDLOCK_ACCESS_FS_TRUNCATE;
    }
    return access;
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
            errno = EINVAL;
            return -1;
        }
        const char *path = (const char *)(path_blob + start);
        if (path[0] != '/') {
            errno = EINVAL;
            return -1;
        }
        int path_fd = open(path, O_PATH | O_DIRECTORY | O_CLOEXEC);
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
        uint64_t allowed = ae_sandbox_landlock_rw_dir_access(abi);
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

// ---------------------------------------------------------------------------
// Linux namespaces, PID-1 reaping, and process hardening
// ---------------------------------------------------------------------------

static int ae_sandbox_write_text_file(const char *path, const char *text) {
    int fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        return -1;
    }
    size_t len = strlen(text);
    size_t done = 0;
    while (done < len) {
        ssize_t written = write(fd, text + done, len - done);
        if (written < 0) {
            if (errno == EINTR) {
                continue;
            }
            int saved = errno;
            (void)close(fd);
            errno = saved;
            return -1;
        }
        done += (size_t)written;
    }
    (void)close(fd);
    return 0;
}

int32_t ae_sandbox_linux_namespaces_apply(int32_t namespace_mask) {
    uid_t uid = geteuid();
    gid_t gid = getegid();
    if (unshare((int)namespace_mask) != 0) {
        // Unprivileged user namespaces may be unavailable; fall back to
        // Landlock + seccomp-BPF confinement.
        return 0;
    }
    if (ae_sandbox_write_text_file("/proc/self/setgroups", "deny\n") != 0) {
        return -1;
    }
    char map[64];
    snprintf(map, sizeof(map), "%u %u 1\n", (unsigned)uid, (unsigned)uid);
    if (ae_sandbox_write_text_file("/proc/self/uid_map", map) != 0) {
        return -1;
    }
    snprintf(map, sizeof(map), "%u %u 1\n", (unsigned)gid, (unsigned)gid);
    if (ae_sandbox_write_text_file("/proc/self/gid_map", map) != 0) {
        return -1;
    }
    if ((namespace_mask & 0x20000000) != 0) {
        pid_t pid = fork();
        if (pid < 0) {
            return -1;
        }
        if (pid == 0) {
            if (prctl(PR_SET_PDEATHSIG, SIGKILL, 0, 0, 0) != 0) {
                _exit(1);
            }
            return 1;
        }
        int status = 0;
        while (waitpid(pid, &status, 0) < 0) {
            if (errno == EINTR) {
                continue;
            }
            _exit(1);
        }
        if (WIFEXITED(status)) {
            _exit(WEXITSTATUS(status));
        }
        if (WIFSIGNALED(status)) {
            _exit(128 + WTERMSIG(status));
        }
        _exit(1);
    }
    return 1;
}

int32_t ae_sandbox_linux_harden_self(void) {
    if (prctl(PR_SET_DUMPABLE, 0, 0, 0, 0) != 0) {
        return -1;
    }
    if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0) {
        return -1;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Pure seccomp-BPF allowlist builder (mirrors linux_seccomp.blood)
// ---------------------------------------------------------------------------

#define AE_SANDBOX_BPF_MAX_INSNS 512

struct AeSandboxBpfProgram {
    struct sock_filter insns[AE_SANDBOX_BPF_MAX_INSNS];
    size_t len;
};

static int ae_bpf_emit(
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

static int ae_bpf_stmt(
    struct AeSandboxBpfProgram *program,
    uint16_t code,
    uint32_t k
) {
    return ae_bpf_emit(program, code, 0, 0, k);
}

static int ae_bpf_jump(
    struct AeSandboxBpfProgram *program,
    uint16_t code,
    uint32_t k,
    uint8_t jt,
    uint8_t jf
) {
    return ae_bpf_emit(program, code, jt, jf, k);
}

static int ae_bpf_deny(
    struct AeSandboxBpfProgram *program,
    uint32_t syscall_nr,
    uint32_t errno_value
) {
    if (ae_bpf_jump(program, BPF_JMP | BPF_JEQ | BPF_K, syscall_nr, 0, 1) != 0) {
        return -1;
    }
    return ae_bpf_stmt(
        program,
        BPF_RET | BPF_K,
        SECCOMP_RET_ERRNO | errno_value
    );
}

struct AeSyscallTable {
    const uint32_t *allow_always;
    size_t allow_always_len;
    const uint32_t *allow_network;
    size_t allow_network_len;
    const uint32_t *allow_fs;
    size_t allow_fs_len;
    const uint32_t *allow_display;
    size_t allow_display_len;
    const uint32_t *deny_eacces;
    size_t deny_eacces_len;
    const uint32_t *deny_eperm;
    size_t deny_eperm_len;
    uint32_t mmap;
    uint32_t mprotect;
    uint32_t clone;
    uint32_t clone3;
    uint32_t socket;
    uint32_t socketpair;
};

#if defined(__x86_64__)

static const uint32_t AE_X86_ALLOW_ALWAYS[] = {
    0, 1, 3, 5, 7, 8, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 25, 28,
    32, 33, 35, 39, 44, 45, 46, 47, 51, 52, 54, 55, 60, 63, 72, 73, 74, 75, 77,
    96, 99, 102, 104, 107, 108, 110, 131, 157, 158, 186, 202, 203, 204, 213,
    217, 218, 228, 229, 230, 231, 232, 233, 234, 270, 271, 273, 274, 281, 290,
    291, 292, 293, 302, 318, 319, 332, 334, 449,
};
static const uint32_t AE_X86_ALLOW_NETWORK[] = {41, 42, 43, 48, 49, 50, 53, 288};
static const uint32_t AE_X86_ALLOW_FS[] = {
    2, 4, 6, 21, 78, 79, 82, 83, 84, 87, 89, 257, 258, 262, 263, 264, 267, 269,
    316, 437, 439,
};
static const uint32_t AE_X86_ALLOW_DISPLAY[] = {42, 48};
static const uint32_t AE_X86_DENY_EACCES[] = {
    2, 4, 6, 21, 79, 82, 83, 84, 87, 89, 257, 258, 262, 263, 264, 267, 269, 316,
    437, 439,
};
static const uint32_t AE_X86_DENY_EPERM[] = {
    41, 42, 43, 49, 50, 53, 57, 58, 59, 101, 272, 288, 308, 310, 311, 322,
};

static const struct AeSyscallTable AE_TABLE = {
    AE_X86_ALLOW_ALWAYS,
    sizeof(AE_X86_ALLOW_ALWAYS) / sizeof(AE_X86_ALLOW_ALWAYS[0]),
    AE_X86_ALLOW_NETWORK,
    sizeof(AE_X86_ALLOW_NETWORK) / sizeof(AE_X86_ALLOW_NETWORK[0]),
    AE_X86_ALLOW_FS,
    sizeof(AE_X86_ALLOW_FS) / sizeof(AE_X86_ALLOW_FS[0]),
    AE_X86_ALLOW_DISPLAY,
    sizeof(AE_X86_ALLOW_DISPLAY) / sizeof(AE_X86_ALLOW_DISPLAY[0]),
    AE_X86_DENY_EACCES,
    sizeof(AE_X86_DENY_EACCES) / sizeof(AE_X86_DENY_EACCES[0]),
    AE_X86_DENY_EPERM,
    sizeof(AE_X86_DENY_EPERM) / sizeof(AE_X86_DENY_EPERM[0]),
    9,
    10,
    56,
    435,
    41,
    53,
};

#elif defined(__aarch64__)

static const uint32_t AE_ARM_ALLOW_ALWAYS[] = {
    19, 20, 21, 22, 23, 24, 25, 29, 32, 46, 57, 59, 61, 62, 63, 64, 65, 66, 67,
    68, 72, 73, 80, 82, 83, 93, 94, 96, 98, 99, 100, 101, 113, 114, 115, 122,
    123, 124, 131, 132, 134, 135, 139, 160, 167, 169, 172, 173, 174, 175, 176,
    177, 178, 179, 204, 205, 206, 207, 208, 209, 211, 212, 214, 215, 216, 233,
    261, 278, 279, 291, 293, 449,
};
static const uint32_t AE_ARM_ALLOW_NETWORK[] = {
    198, 199, 200, 201, 202, 203, 210, 242,
};
static const uint32_t AE_ARM_ALLOW_FS[] = {
    17, 34, 35, 38, 48, 56, 78, 79, 276, 437, 439,
};
static const uint32_t AE_ARM_ALLOW_DISPLAY[] = {203, 210};
static const uint32_t AE_ARM_DENY_EACCES[] = {
    17, 34, 35, 38, 48, 56, 78, 79, 276, 437, 439,
};
static const uint32_t AE_ARM_DENY_EPERM[] = {
    97, 117, 198, 199, 200, 201, 202, 203, 221, 242, 268, 270, 271, 281,
};

static const struct AeSyscallTable AE_TABLE = {
    AE_ARM_ALLOW_ALWAYS,
    sizeof(AE_ARM_ALLOW_ALWAYS) / sizeof(AE_ARM_ALLOW_ALWAYS[0]),
    AE_ARM_ALLOW_NETWORK,
    sizeof(AE_ARM_ALLOW_NETWORK) / sizeof(AE_ARM_ALLOW_NETWORK[0]),
    AE_ARM_ALLOW_FS,
    sizeof(AE_ARM_ALLOW_FS) / sizeof(AE_ARM_ALLOW_FS[0]),
    AE_ARM_ALLOW_DISPLAY,
    sizeof(AE_ARM_ALLOW_DISPLAY) / sizeof(AE_ARM_ALLOW_DISPLAY[0]),
    AE_ARM_DENY_EACCES,
    sizeof(AE_ARM_DENY_EACCES) / sizeof(AE_ARM_DENY_EACCES[0]),
    AE_ARM_DENY_EPERM,
    sizeof(AE_ARM_DENY_EPERM) / sizeof(AE_ARM_DENY_EPERM[0]),
    222,
    226,
    220,
    435,
    198,
    199,
};

#endif

static int ae_u32_contains(const uint32_t *values, size_t len, uint32_t target) {
    for (size_t i = 0; i < len; i += 1) {
        if (values[i] == target) {
            return 1;
        }
    }
    return 0;
}

static void ae_u32_sort(uint32_t *values, size_t len) {
    for (size_t i = 1; i < len; i += 1) {
        uint32_t key = values[i];
        size_t j = i;
        while (j > 0 && values[j - 1] > key) {
            values[j] = values[j - 1];
            j -= 1;
        }
        values[j] = key;
    }
}

static int ae_u32_push_unique(uint32_t *values, size_t cap, size_t *len, uint32_t value) {
    if (ae_u32_contains(values, *len, value)) {
        return 0;
    }
    if (*len >= cap) {
        errno = E2BIG;
        return -1;
    }
    values[*len] = value;
    *len += 1;
    return 0;
}

static int ae_build_seccomp_program(
    int32_t filter_kind,
    int32_t allow_fs_arg,
    struct AeSandboxBpfProgram *program
) {
    program->len = 0;
    if (filter_kind != AE_SANDBOX_FILTER_STRICT
        && filter_kind != AE_SANDBOX_FILTER_NETWORK_BROKER
        && filter_kind != AE_SANDBOX_FILTER_DISPLAY_BROKER) {
        errno = EINVAL;
        return -1;
    }
    int allow_fs = allow_fs_arg != 0 ? 1 : 0;
    uint32_t allowed[160];
    size_t allowed_len = 0;
    for (size_t i = 0; i < AE_TABLE.allow_always_len; i += 1) {
        uint32_t nr = AE_TABLE.allow_always[i];
        if (!allow_fs && ae_u32_contains(
                AE_TABLE.deny_eacces,
                AE_TABLE.deny_eacces_len,
                nr
            )) {
            continue;
        }
        if (ae_u32_push_unique(allowed, 160, &allowed_len, nr) != 0) {
            return -1;
        }
    }
    if (allow_fs) {
        for (size_t i = 0; i < AE_TABLE.allow_fs_len; i += 1) {
            if (ae_u32_push_unique(allowed, 160, &allowed_len, AE_TABLE.allow_fs[i]) != 0) {
                return -1;
            }
        }
    }
    if (filter_kind == AE_SANDBOX_FILTER_NETWORK_BROKER) {
        for (size_t i = 0; i < AE_TABLE.allow_network_len; i += 1) {
            if (ae_u32_push_unique(allowed, 160, &allowed_len, AE_TABLE.allow_network[i]) != 0) {
                return -1;
            }
        }
    } else if (filter_kind == AE_SANDBOX_FILTER_DISPLAY_BROKER) {
        for (size_t i = 0; i < AE_TABLE.allow_display_len; i += 1) {
            if (ae_u32_push_unique(allowed, 160, &allowed_len, AE_TABLE.allow_display[i]) != 0) {
                return -1;
            }
        }
    }
    ae_u32_sort(allowed, allowed_len);

    if (ae_bpf_stmt(program, BPF_LD | BPF_W | BPF_ABS, (uint32_t)offsetof(struct seccomp_data, arch)) != 0) {
        return -1;
    }
    if (ae_bpf_jump(program, BPF_JMP | BPF_JEQ | BPF_K, (uint32_t)AE_SANDBOX_AUDIT_ARCH, 1, 0) != 0) {
        return -1;
    }
    if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_KILL_PROCESS) != 0) {
        return -1;
    }
    if (ae_bpf_stmt(program, BPF_LD | BPF_W | BPF_ABS, (uint32_t)offsetof(struct seccomp_data, nr)) != 0) {
        return -1;
    }

    for (int i = 0; i < 2; i += 1) {
        uint32_t prot_syscall = i == 0 ? AE_TABLE.mmap : AE_TABLE.mprotect;
        if (ae_bpf_jump(program, BPF_JMP | BPF_JEQ | BPF_K, prot_syscall, 0, 7) != 0) {
            return -1;
        }
        if (ae_bpf_stmt(program, BPF_LD | BPF_W | BPF_ABS, (uint32_t)offsetof(struct seccomp_data, args[2]) + 4) != 0) {
            return -1;
        }
        if (ae_bpf_jump(program, BPF_JMP | BPF_JEQ | BPF_K, 0, 1, 0) != 0) {
            return -1;
        }
        if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_ERRNO | 1U) != 0) {
            return -1;
        }
        if (ae_bpf_stmt(program, BPF_LD | BPF_W | BPF_ABS, (uint32_t)offsetof(struct seccomp_data, args[2])) != 0) {
            return -1;
        }
        if (ae_bpf_jump(program, BPF_JMP | BPF_JSET | BPF_K, 0x4U, 0, 1) != 0) {
            return -1;
        }
        if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_ERRNO | 1U) != 0) {
            return -1;
        }
        if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_ALLOW) != 0) {
            return -1;
        }
    }

    if (ae_bpf_jump(program, BPF_JMP | BPF_JEQ | BPF_K, AE_TABLE.clone3, 0, 1) != 0) {
        return -1;
    }
    if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_ERRNO | 38U) != 0) {
        return -1;
    }

    if (ae_bpf_jump(program, BPF_JMP | BPF_JEQ | BPF_K, AE_TABLE.clone, 0, 11) != 0) {
        return -1;
    }
    if (ae_bpf_stmt(program, BPF_LD | BPF_W | BPF_ABS, (uint32_t)offsetof(struct seccomp_data, args[0]) + 4) != 0) {
        return -1;
    }
    if (ae_bpf_jump(program, BPF_JMP | BPF_JEQ | BPF_K, 0, 1, 0) != 0) {
        return -1;
    }
    if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_ERRNO | 1U) != 0) {
        return -1;
    }
    if (ae_bpf_stmt(program, BPF_LD | BPF_W | BPF_ABS, (uint32_t)offsetof(struct seccomp_data, args[0])) != 0) {
        return -1;
    }
    if (ae_bpf_jump(program, BPF_JMP | BPF_JSET | BPF_K, 0x7E020080U, 0, 1) != 0) {
        return -1;
    }
    if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_ERRNO | 1U) != 0) {
        return -1;
    }
    if (ae_bpf_jump(program, BPF_JMP | BPF_JSET | BPF_K, 0x00010000U, 1, 0) != 0) {
        return -1;
    }
    if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_ERRNO | 1U) != 0) {
        return -1;
    }
    if (ae_bpf_jump(program, BPF_JMP | BPF_JSET | BPF_K, 0x00000100U, 1, 0) != 0) {
        return -1;
    }
    if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_ERRNO | 1U) != 0) {
        return -1;
    }
    if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_ALLOW) != 0) {
        return -1;
    }

    if (filter_kind == AE_SANDBOX_FILTER_DISPLAY_BROKER) {
        for (int i = 0; i < 2; i += 1) {
            uint32_t socket_syscall = i == 0 ? AE_TABLE.socket : AE_TABLE.socketpair;
            if (ae_bpf_jump(program, BPF_JMP | BPF_JEQ | BPF_K, socket_syscall, 0, 6) != 0) {
                return -1;
            }
            if (ae_bpf_stmt(program, BPF_LD | BPF_W | BPF_ABS, (uint32_t)offsetof(struct seccomp_data, args[0]) + 4) != 0) {
                return -1;
            }
            if (ae_bpf_jump(program, BPF_JMP | BPF_JEQ | BPF_K, 0, 0, 3) != 0) {
                return -1;
            }
            if (ae_bpf_stmt(program, BPF_LD | BPF_W | BPF_ABS, (uint32_t)offsetof(struct seccomp_data, args[0])) != 0) {
                return -1;
            }
            if (ae_bpf_jump(program, BPF_JMP | BPF_JEQ | BPF_K, 1U, 0, 1) != 0) {
                return -1;
            }
            if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_ALLOW) != 0) {
                return -1;
            }
            if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_ERRNO | 1U) != 0) {
                return -1;
            }
        }
    }

    if (!allow_fs) {
        for (size_t i = 0; i < AE_TABLE.deny_eacces_len; i += 1) {
            if (ae_bpf_deny(program, AE_TABLE.deny_eacces[i], 13U) != 0) {
                return -1;
            }
        }
    }

    for (size_t i = 0; i < AE_TABLE.deny_eperm_len; i += 1) {
        uint32_t nr = AE_TABLE.deny_eperm[i];
        if (ae_u32_contains(allowed, allowed_len, nr)) {
            continue;
        }
        if (ae_bpf_deny(program, nr, 1U) != 0) {
            return -1;
        }
    }

    for (size_t i = 0; i < allowed_len; i += 1) {
        if (ae_bpf_jump(program, BPF_JMP | BPF_JEQ | BPF_K, allowed[i], 0, 1) != 0) {
            return -1;
        }
        if (ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_ALLOW) != 0) {
            return -1;
        }
    }

    return ae_bpf_stmt(program, BPF_RET | BPF_K, SECCOMP_RET_KILL_PROCESS);
}

int32_t ae_sandbox_linux_seccomp_apply(int32_t filter_kind, int32_t allow_fs) {
    struct AeSandboxBpfProgram program;
    if (ae_build_seccomp_program(filter_kind, allow_fs, &program) != 0) {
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

int32_t ae_sandbox_check_fork_blocked(void) {
    pid_t pid = fork();
    if (pid == 0) {
        _exit(0);
    }
    if (pid < 0) {
        int err = errno;
        return (err == EPERM || err == EACCES) ? 1 : 0;
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
    }
    return 0;
}

int32_t ae_sandbox_check_ptrace_blocked(void) {
    long rc = ptrace(PTRACE_SEIZE, 0, 0, 0);
    if (rc < 0) {
        int err = errno;
        return (err == EPERM || err == EACCES) ? 1 : 0;
    }
    return 0;
}

int32_t ae_sandbox_check_dynamic_code_blocked(void) {
    void *page = mmap(
        NULL,
        4096,
        PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS,
        -1,
        0
    );
    if (page == MAP_FAILED) {
        return 0;
    }
    int rc = mprotect(page, 4096, PROT_READ | PROT_EXEC);
    int err = errno;
    (void)munmap(page, 4096);
    if (rc < 0) {
        return (err == EPERM || err == EACCES) ? 1 : 0;
    }
    return 0;
}

int32_t ae_sandbox_check_mach_lookup_blocked(void) {
    return 1;
}

int32_t ae_sandbox_check_posix_shm_blocked(void) {
    return 1;
}

int32_t ae_sandbox_macos_apply_profile(
    const uint8_t *profile,
    size_t profile_len,
    uint8_t *error_buf,
    size_t error_len
) {
    (void)profile;
    (void)profile_len;
    if (error_buf != NULL && error_len > 0) {
        snprintf((char *)error_buf, error_len, "%s", "macOS Seatbelt unavailable");
    }
    return 1;
}

#else

int32_t ae_sandbox_macos_apply_profile(
    const uint8_t *profile,
    size_t profile_len,
    uint8_t *error_buf,
    size_t error_len
) {
    (void)profile;
    (void)profile_len;
    if (error_buf != NULL && error_len > 0) {
        error_buf[0] = 0;
    }
    return 1;
}

int32_t ae_sandbox_linux_seccomp_apply(int32_t filter_kind, int32_t allow_fs) {
    (void)filter_kind;
    (void)allow_fs;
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

int32_t ae_sandbox_linux_namespaces_apply(int32_t namespace_mask) {
    (void)namespace_mask;
    errno = ENOSYS;
    return -1;
}

int32_t ae_sandbox_linux_harden_self(void) {
    errno = ENOSYS;
    return -1;
}

int32_t ae_sandbox_check_fork_blocked(void) {
    return 0;
}

int32_t ae_sandbox_check_ptrace_blocked(void) {
    return 0;
}

int32_t ae_sandbox_check_dynamic_code_blocked(void) {
    return 0;
}

int32_t ae_sandbox_check_mach_lookup_blocked(void) {
    return 1;
}

int32_t ae_sandbox_check_posix_shm_blocked(void) {
    return 1;
}

int32_t ae_sandbox_guard_fd(
    int32_t fd,
    uint64_t guard_id,
    uint32_t flags
) {
    (void)fd;
    (void)guard_id;
    (void)flags;
    errno = ENOSYS;
    return -1;
}

#endif
