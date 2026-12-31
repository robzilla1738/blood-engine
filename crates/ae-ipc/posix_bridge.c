// C shim for real POSIX shared memory, SCM_RIGHTS descriptor passing, and OS
// process supervision used by `ae-ipc` (and its FFI consumers).
//
// Blood has no `unsafe`; every mmap/memfd_open/shm_open/fcntl/sendmsg/recvmsg
// and process syscall lives here behind bounded C ABI entry points. No heap
// pointer or mapping address ever crosses the ABI: shared-memory objects are
// referenced by small integer handles stored in a fixed table, and every
// length is validated against the recorded object size before access.

#if defined(__linux__)
#define _GNU_SOURCE
#elif defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>

#if !defined(_WIN32)

#include <signal.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <unistd.h>

#ifndef O_CLOEXEC
#define O_CLOEXEC 02000000
#endif
#ifndef FD_CLOEXEC
#define FD_CLOEXEC 1
#endif

#define AE_IPC_SHM_MAX_HANDLES 128
#define AE_IPC_SHM_MAX_NAME 255
#define AE_IPC_SHM_SEAL_SEAL 0x0001
#define AE_IPC_SHM_SEAL_SHRINK 0x0002
#define AE_IPC_SHM_SEAL_GROW 0x0004
#define AE_IPC_SHM_SEAL_WRITE 0x0008
#define AE_IPC_SHM_SEALS_VALID 0x000f

#if defined(__linux__)
#ifndef F_ADD_SEALS
#define F_ADD_SEALS 1033
#endif
#ifndef F_GET_SEALS
#define F_GET_SEALS 1034
#endif
#ifndef MFD_CLOEXEC
#define MFD_CLOEXEC 0x0001U
#endif
#ifndef MFD_ALLOW_SEALING
#define MFD_ALLOW_SEALING 0x0002U
#endif
#endif

struct AeIpcShmHandle {
    int used;
    int fd;
    void *map;
    size_t map_len;
    size_t size;
    int writable;
    int seals;
    int unlinked;
    int is_memfd;
    char name[AE_IPC_SHM_MAX_NAME + 1];
};

extern char **environ;

static struct AeIpcShmHandle ae_ipc_shm_table[AE_IPC_SHM_MAX_HANDLES];

static int ae_ipc_copy_name(
    const uint8_t *name,
    size_t name_len,
    char out[AE_IPC_SHM_MAX_NAME + 1]
) {
    if (name == NULL || name_len == 0 || name_len > AE_IPC_SHM_MAX_NAME) {
        return -EINVAL;
    }
    if (name[0] != '/') {
        return -EINVAL;
    }
    for (size_t i = 0; i < name_len; i += 1) {
        if (name[i] == 0 || name[i] == '/') {
            if (i == 0) {
                continue;
            }
            return -EINVAL;
        }
    }
    memcpy(out, name, name_len);
    out[name_len] = 0;
    return 0;
}

static struct AeIpcShmHandle *ae_ipc_shm_lookup(uint64_t handle) {
    if (handle == 0 || handle > AE_IPC_SHM_MAX_HANDLES) {
        return NULL;
    }
    struct AeIpcShmHandle *slot = &ae_ipc_shm_table[handle - 1];
    if (!slot->used) {
        return NULL;
    }
    return slot;
}

static int ae_ipc_shm_alloc_slot(void) {
    for (int i = 0; i < AE_IPC_SHM_MAX_HANDLES; i += 1) {
        if (!ae_ipc_shm_table[i].used) {
            return i;
        }
    }
    return -1;
}

static int ae_ipc_fd_set_cloexec(int fd) {
    int flags = fcntl(fd, F_GETFD);
    if (flags < 0) {
        return -1;
    }
    return fcntl(fd, F_SETFD, flags | FD_CLOEXEC);
}

int32_t ae_ipc_memfd_available(void) {
#if defined(__linux__)
    int fd = memfd_create("ae-ipc-probe", MFD_CLOEXEC | MFD_ALLOW_SEALING);
    if (fd >= 0) {
        (void)close(fd);
        return 1;
    }
    return 0;
#else
    return 0;
#endif
}

int64_t ae_ipc_shm_create(
    const uint8_t *name,
    size_t name_len,
    uint64_t size,
    int32_t mode
) {
    char cname[AE_IPC_SHM_MAX_NAME + 1];
    int name_rc = ae_ipc_copy_name(name, name_len, cname);
    if (name_rc != 0) {
        return (int64_t)name_rc;
    }
    if (size > (uint64_t)SIZE_MAX) {
        return -EINVAL;
    }
    int slot_index = ae_ipc_shm_alloc_slot();
    if (slot_index < 0) {
        return -EMFILE;
    }
    int fd = -1;
    int is_memfd = 0;
    if (mode == 1) {
#if defined(__linux__)
        fd = memfd_create(cname + 1, MFD_CLOEXEC | MFD_ALLOW_SEALING);
        if (fd >= 0) {
            is_memfd = 1;
        }
#endif
        if (fd < 0) {
            fd = shm_open(cname, O_RDWR | O_CREAT | O_EXCL, 0600);
            if (fd < 0) {
                return -(int64_t)errno;
            }
        }
    } else {
        fd = shm_open(cname, O_RDWR | O_CREAT | O_EXCL, 0600);
        if (fd < 0) {
            return -(int64_t)errno;
        }
        (void)ae_ipc_fd_set_cloexec(fd);
    }
    if ((size_t)size > 0 && ftruncate(fd, (off_t)size) != 0) {
        int saved = errno;
        (void)close(fd);
        if (!is_memfd) {
            (void)shm_unlink(cname);
        }
        return -(int64_t)saved;
    }
    struct stat created_st;
    size_t physical = (size_t)size;
    if (fstat(fd, &created_st) == 0 && created_st.st_size > 0) {
        physical = (size_t)created_st.st_size;
    }
    size_t map_len = physical == 0 ? 1 : physical;
    void *map = mmap(NULL, map_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (map == MAP_FAILED) {
        int saved = errno;
        (void)close(fd);
        if (!is_memfd) {
            (void)shm_unlink(cname);
        }
        return -(int64_t)saved;
    }
    struct AeIpcShmHandle *slot = &ae_ipc_shm_table[slot_index];
    memset(slot, 0, sizeof(*slot));
    slot->used = 1;
    slot->fd = fd;
    slot->map = map;
    slot->map_len = map_len;
    slot->size = (size_t)size;
    slot->writable = 1;
    slot->seals = 0;
    slot->unlinked = 0;
    slot->is_memfd = is_memfd;
    memcpy(slot->name, cname, sizeof(cname));
    if (mode == 1 && !is_memfd) {
        (void)shm_unlink(cname);
    }
    return (int64_t)(slot_index + 1);
}

int64_t ae_ipc_shm_open(
    const uint8_t *name,
    size_t name_len,
    int32_t writable
) {
    char cname[AE_IPC_SHM_MAX_NAME + 1];
    int name_rc = ae_ipc_copy_name(name, name_len, cname);
    if (name_rc != 0) {
        return (int64_t)name_rc;
    }
    int slot_index = ae_ipc_shm_alloc_slot();
    if (slot_index < 0) {
        return -EMFILE;
    }
    int fd = shm_open(cname, writable != 0 ? O_RDWR : O_RDONLY, 0);
    if (fd < 0) {
        return -(int64_t)errno;
    }
    (void)ae_ipc_fd_set_cloexec(fd);
    struct stat st;
    if (fstat(fd, &st) != 0) {
        int saved = errno;
        (void)close(fd);
        return -(int64_t)saved;
    }
    size_t size = st.st_size < 0 ? 0 : (size_t)st.st_size;
    size_t map_len = size == 0 ? 1 : size;
    int prot = writable != 0 ? (PROT_READ | PROT_WRITE) : PROT_READ;
    void *map = mmap(NULL, map_len, prot, MAP_SHARED, fd, 0);
    if (map == MAP_FAILED) {
        int saved = errno;
        (void)close(fd);
        return -(int64_t)saved;
    }
    struct AeIpcShmHandle *slot = &ae_ipc_shm_table[slot_index];
    memset(slot, 0, sizeof(*slot));
    slot->used = 1;
    slot->fd = fd;
    slot->map = map;
    slot->map_len = map_len;
    slot->size = size;
    slot->writable = writable != 0 ? 1 : 0;
    slot->seals = 0;
    slot->unlinked = 0;
    slot->is_memfd = 0;
    memcpy(slot->name, cname, sizeof(cname));
    return (int64_t)(slot_index + 1);
}

int64_t ae_ipc_shm_write(
    uint64_t handle,
    uint64_t offset,
    const uint8_t *data,
    size_t len
) {
    struct AeIpcShmHandle *slot = ae_ipc_shm_lookup(handle);
    if (slot == NULL) {
        return -EBADF;
    }
    if (len == 0) {
        return 0;
    }
    if (data == NULL) {
        return -EINVAL;
    }
    if (!slot->writable || (slot->seals & AE_IPC_SHM_SEAL_WRITE) != 0) {
        return -EPERM;
    }
    if (offset > slot->size || len > slot->size - (size_t)offset) {
        return -EINVAL;
    }
    memcpy((uint8_t *)slot->map + offset, data, len);
    return (int64_t)len;
}

int64_t ae_ipc_shm_read(
    uint64_t handle,
    uint64_t offset,
    uint8_t *out,
    size_t cap
) {
    struct AeIpcShmHandle *slot = ae_ipc_shm_lookup(handle);
    if (slot == NULL) {
        return -EBADF;
    }
    if (offset > slot->size) {
        return -EINVAL;
    }
    size_t available = slot->size - (size_t)offset;
    size_t take = cap < available ? cap : available;
    if (take == 0) {
        return 0;
    }
    if (out == NULL) {
        return -EINVAL;
    }
    memcpy(out, (const uint8_t *)slot->map + offset, take);
    return (int64_t)take;
}

int64_t ae_ipc_shm_size(uint64_t handle) {
    struct AeIpcShmHandle *slot = ae_ipc_shm_lookup(handle);
    if (slot == NULL) {
        return -EBADF;
    }
    if (slot->size > (size_t)INT64_MAX) {
        return -EOVERFLOW;
    }
    return (int64_t)slot->size;
}

int32_t ae_ipc_shm_resize(uint64_t handle, uint64_t size) {
    struct AeIpcShmHandle *slot = ae_ipc_shm_lookup(handle);
    if (slot == NULL) {
        return -EBADF;
    }
    if (slot->unlinked) {
        return -EINVAL;
    }
    if (size > (uint64_t)SIZE_MAX) {
        return -EINVAL;
    }
    if ((size_t)size > slot->size && (slot->seals & AE_IPC_SHM_SEAL_GROW) != 0) {
        return -EPERM;
    }
    if ((size_t)size < slot->size && (slot->seals & AE_IPC_SHM_SEAL_SHRINK) != 0) {
        return -EPERM;
    }
    if ((size_t)size == slot->size) {
        return 0;
    }
    if ((size_t)size <= slot->map_len) {
        int trunc_rc = ftruncate(slot->fd, (off_t)size);
        if (trunc_rc != 0) {
#if defined(__APPLE__)
            // macOS POSIX shared memory fixes its size at first ftruncate;
            // shrink/grow within the already-mapped page range is enforced
            // through the handle table bounds.
            slot->size = (size_t)size;
            return 0;
#else
            return -errno;
#endif
        }
        slot->size = (size_t)size;
        return 0;
    }
    if (ftruncate(slot->fd, (off_t)size) != 0) {
        return -errno;
    }
    struct stat resized_st;
    size_t physical = (size_t)size;
    if (fstat(slot->fd, &resized_st) == 0 && resized_st.st_size > 0) {
        physical = (size_t)resized_st.st_size;
    }
    size_t map_len = physical == 0 ? 1 : physical;
    int prot = PROT_READ;
    if (slot->writable && (slot->seals & AE_IPC_SHM_SEAL_WRITE) == 0) {
        prot |= PROT_WRITE;
    }
    void *map = mmap(NULL, map_len, prot, MAP_SHARED, slot->fd, 0);
    if (map == MAP_FAILED) {
        return -errno;
    }
    (void)munmap(slot->map, slot->map_len);
    slot->map = map;
    slot->map_len = map_len;
    slot->size = (size_t)size;
    return 0;
}

int32_t ae_ipc_shm_seal(uint64_t handle, int32_t bits) {
    struct AeIpcShmHandle *slot = ae_ipc_shm_lookup(handle);
    if (slot == NULL) {
        return -EBADF;
    }
    if (bits <= 0 || (bits & ~AE_IPC_SHM_SEALS_VALID) != 0) {
        return -EINVAL;
    }
    if (slot->unlinked) {
        return -EINVAL;
    }
    if ((slot->seals & AE_IPC_SHM_SEAL_SEAL) != 0) {
        return -EPERM;
    }
    if ((slot->seals & bits) != 0) {
        return -EINVAL;
    }
#if defined(__linux__)
    if (slot->is_memfd) {
        int write_seal = (bits & AE_IPC_SHM_SEAL_WRITE) != 0;
        void *saved_map = NULL;
        size_t saved_map_len = slot->map_len;
        if (write_seal) {
            saved_map = slot->map;
            if (munmap(saved_map, saved_map_len) != 0) {
                return -errno;
            }
            slot->map = NULL;
        }
        int rc = fcntl(slot->fd, F_ADD_SEALS, bits);
        int saved_errno = rc == 0 ? 0 : errno;
        if (write_seal) {
            void *remapped = mmap(
                NULL,
                saved_map_len,
                PROT_READ,
                MAP_SHARED,
                slot->fd,
                0
            );
            if (remapped == MAP_FAILED) {
                if (rc == 0) {
                    slot->seals |= bits;
                }
                slot->map = NULL;
                return -errno;
            }
            slot->map = remapped;
        }
        if (rc == 0) {
            slot->seals |= bits;
            return 0;
        }
        if (saved_errno != EINVAL && saved_errno != ENOSYS
            && saved_errno != EOPNOTSUPP && saved_errno != EPERM) {
            return -saved_errno;
        }
    }
#endif
    slot->seals |= bits;
    if ((slot->seals & AE_IPC_SHM_SEAL_WRITE) != 0) {
        if (mprotect(slot->map, slot->map_len, PROT_READ) != 0) {
            return -errno;
        }
    }
    return 0;
}

int32_t ae_ipc_shm_seals(uint64_t handle) {
    struct AeIpcShmHandle *slot = ae_ipc_shm_lookup(handle);
    if (slot == NULL) {
        return -EBADF;
    }
    return slot->seals;
}

int64_t ae_ipc_shm_adopt(int32_t raw_fd, int32_t writable) {
    if (raw_fd < 0) {
        return -EBADF;
    }
    int slot_index = ae_ipc_shm_alloc_slot();
    if (slot_index < 0) {
        return -EMFILE;
    }
    struct stat st;
    if (fstat(raw_fd, &st) != 0) {
        return -(int64_t)errno;
    }
    size_t size = st.st_size < 0 ? 0 : (size_t)st.st_size;
    size_t map_len = size == 0 ? 1 : size;
    int prot = writable != 0 ? (PROT_READ | PROT_WRITE) : PROT_READ;
    void *map = mmap(NULL, map_len, prot, MAP_SHARED, raw_fd, 0);
    if (map == MAP_FAILED) {
        return -(int64_t)errno;
    }
    (void)ae_ipc_fd_set_cloexec(raw_fd);
    struct AeIpcShmHandle *slot = &ae_ipc_shm_table[slot_index];
    memset(slot, 0, sizeof(*slot));
    slot->used = 1;
    slot->fd = raw_fd;
    slot->map = map;
    slot->map_len = map_len;
    slot->size = size;
    slot->writable = writable != 0 ? 1 : 0;
    slot->seals = 0;
    slot->unlinked = 0;
    slot->is_memfd = 0;
    return (int64_t)(slot_index + 1);
}

int32_t ae_ipc_shm_raw_fd(uint64_t handle) {
    struct AeIpcShmHandle *slot = ae_ipc_shm_lookup(handle);
    if (slot == NULL) {
        return -EBADF;
    }
    return slot->fd;
}

int32_t ae_ipc_shm_unlink(const uint8_t *name, size_t name_len) {
    char cname[AE_IPC_SHM_MAX_NAME + 1];
    int name_rc = ae_ipc_copy_name(name, name_len, cname);
    if (name_rc != 0) {
        return name_rc;
    }
    int rc = shm_unlink(cname);
    if (rc != 0) {
        return -errno;
    }
    for (int i = 0; i < AE_IPC_SHM_MAX_HANDLES; i += 1) {
        if (ae_ipc_shm_table[i].used
            && strcmp(ae_ipc_shm_table[i].name, cname) == 0) {
            ae_ipc_shm_table[i].unlinked = 1;
        }
    }
    return 0;
}

int32_t ae_ipc_shm_close(uint64_t handle) {
    struct AeIpcShmHandle *slot = ae_ipc_shm_lookup(handle);
    if (slot == NULL) {
        return -EBADF;
    }
    if (slot->map != NULL) {
        if (munmap(slot->map, slot->map_len) != 0) {
            int saved = errno;
            (void)close(slot->fd);
            memset(slot, 0, sizeof(*slot));
            return -saved;
        }
    }
    int rc = 0;
    if (close(slot->fd) != 0) {
        rc = -errno;
    }
    memset(slot, 0, sizeof(*slot));
    return rc;
}

// ---------------------------------------------------------------------------
// Unix socket pair and SCM_RIGHTS descriptor transport
// ---------------------------------------------------------------------------

static void ae_ipc_disable_sigpipe(int fd) {
#if defined(SO_NOSIGPIPE)
    int one = 1;
    (void)setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one));
#else
    (void)fd;
#endif
}

int32_t ae_ipc_socketpair_fds(int32_t *a, int32_t *b) {
    if (a == NULL || b == NULL) {
        return -EINVAL;
    }
    int sv[2] = { -1, -1 };
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
        return -errno;
    }
    for (int i = 0; i < 2; i += 1) {
        if (ae_ipc_fd_set_cloexec(sv[i]) != 0) {
            int saved = errno;
            (void)close(sv[0]);
            (void)close(sv[1]);
            return -saved;
        }
        ae_ipc_disable_sigpipe(sv[i]);
    }
    *a = sv[0];
    *b = sv[1];
    return 0;
}

int64_t ae_ipc_send_fd(
    int32_t sock,
    int32_t fd,
    const uint8_t *data,
    size_t len
) {
    if (sock < 0 || fd < 0 || data == NULL || len == 0 || len > 65536) {
        return -EINVAL;
    }
    struct iovec iov;
    iov.iov_base = (void *)data;
    iov.iov_len = len;
    char control[CMSG_SPACE(sizeof(int))];
    memset(control, 0, sizeof(control));
    struct msghdr msg;
    memset(&msg, 0, sizeof(msg));
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    msg.msg_control = control;
    msg.msg_controllen = sizeof(control);
    struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg);
    if (cmsg == NULL) {
        return -EINVAL;
    }
    cmsg->cmsg_level = SOL_SOCKET;
    cmsg->cmsg_type = SCM_RIGHTS;
    cmsg->cmsg_len = CMSG_LEN(sizeof(int));
    memcpy(CMSG_DATA(cmsg), &fd, sizeof(int));
    int flags = 0;
#if defined(MSG_NOSIGNAL)
    flags |= MSG_NOSIGNAL;
#endif
    for (;;) {
        ssize_t sent = sendmsg(sock, &msg, flags);
        if (sent < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -(int64_t)errno;
        }
        if (sent == 0) {
            return -EPIPE;
        }
        if ((size_t)sent < len) {
            // SCM_RIGHTS was delivered with the first bytes; send the rest as
            // ordinary stream data so the frame stays contiguous.
            size_t done = (size_t)sent;
            while (done < len) {
                ssize_t more = send(
                    sock,
                    data + done,
                    len - done,
                    flags
                );
                if (more < 0) {
                    if (errno == EINTR) {
                        continue;
                    }
                    return -(int64_t)errno;
                }
                done += (size_t)more;
            }
        }
        return (int64_t)len;
    }
}

struct AeIpcFdPacket {
    int32_t fd;
    int64_t len;
};

struct AeIpcFdPacket ae_ipc_recv_fd(int32_t sock, uint8_t *out, size_t cap) {
    struct AeIpcFdPacket packet;
    packet.fd = -1;
    packet.len = -EINVAL;
    if (sock < 0 || out == NULL || cap == 0 || cap > 65536) {
        return packet;
    }
    struct iovec iov;
    iov.iov_base = out;
    iov.iov_len = cap;
    char control[CMSG_SPACE(sizeof(int)) + 64];
    for (;;) {
        memset(control, 0, sizeof(control));
        struct msghdr msg;
        memset(&msg, 0, sizeof(msg));
        msg.msg_iov = &iov;
        msg.msg_iovlen = 1;
        msg.msg_control = control;
        msg.msg_controllen = sizeof(control);
        ssize_t got = recvmsg(sock, &msg, 0);
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            packet.fd = -1;
            packet.len = -(int64_t)errno;
            return packet;
        }
        if (got == 0) {
            packet.fd = -1;
            packet.len = 0;
            return packet;
        }
        int received_fd = -1;
        int bad_control = 0;
        for (struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg);
             cmsg != NULL;
             cmsg = CMSG_NXTHDR(&msg, cmsg)) {
            if (cmsg->cmsg_level != SOL_SOCKET || cmsg->cmsg_type != SCM_RIGHTS) {
                continue;
            }
            size_t payload = cmsg->cmsg_len - CMSG_LEN(0);
            size_t count = payload / sizeof(int);
            if (count == 0) {
                continue;
            }
            for (size_t i = 0; i < count; i += 1) {
                int fd = -1;
                memcpy(&fd, CMSG_DATA(cmsg) + i * sizeof(int), sizeof(int));
                if (fd < 0 || fd > 1000000) {
                    continue;
                }
                if (i == 0 && received_fd < 0 && !bad_control) {
                    received_fd = fd;
                } else {
                    (void)close(fd);
                }
            }
            if (count > 1) {
                bad_control = 1;
            }
        }
        if (msg.msg_flags & MSG_CTRUNC) {
            if (received_fd >= 0) {
                (void)close(received_fd);
            }
            packet.fd = -1;
            packet.len = -(int64_t)EMSGSIZE;
            return packet;
        }
        if (received_fd >= 0) {
            if (ae_ipc_fd_set_cloexec(received_fd) != 0) {
                int saved = errno;
                (void)close(received_fd);
                packet.fd = -1;
                packet.len = -(int64_t)saved;
                return packet;
            }
        }
        if (bad_control) {
            if (received_fd >= 0) {
                (void)close(received_fd);
            }
            packet.fd = -1;
            packet.len = -(int64_t)EINVAL;
            return packet;
        }
        packet.fd = received_fd;
        packet.len = (int64_t)got;
        return packet;
    }
}

int64_t ae_ipc_send_frame(int32_t sock, int32_t fd, const uint8_t *payload, size_t len) {
    if (sock < 0 || (payload == NULL && len != 0) || len > 65536) {
        return -EINVAL;
    }
    if (len > (size_t)UINT32_MAX) {
        return -EINVAL;
    }
    size_t total = len + 4;
    uint8_t *framed = (uint8_t *)malloc(total);
    if (framed == NULL) {
        return -ENOMEM;
    }
    framed[0] = (uint8_t)(len & 0xff);
    framed[1] = (uint8_t)((len >> 8) & 0xff);
    framed[2] = (uint8_t)((len >> 16) & 0xff);
    framed[3] = (uint8_t)((len >> 24) & 0xff);
    if (len != 0) {
        memcpy(framed + 4, payload, len);
    }
    int64_t rc;
    if (fd >= 0) {
        rc = ae_ipc_send_fd(sock, fd, framed, total);
    } else {
        size_t done = 0;
        int flags = 0;
#if defined(MSG_NOSIGNAL)
        flags |= MSG_NOSIGNAL;
#endif
        rc = 0;
        while (done < total) {
            ssize_t sent = send(sock, framed + done, total - done, flags);
            if (sent < 0) {
                if (errno == EINTR) {
                    continue;
                }
                rc = -(int64_t)errno;
                break;
            }
            if (sent == 0) {
                rc = -EPIPE;
                break;
            }
            done += (size_t)sent;
        }
        if (rc == 0 && done == total) {
            rc = (int64_t)total;
        }
    }
    free(framed);
    return rc;
}

struct AeIpcFramePacket {
    int32_t fd;
    int64_t len;
};

struct AeIpcFramePacket ae_ipc_recv_frame(int32_t sock, uint8_t *out, size_t cap) {
    struct AeIpcFramePacket packet;
    packet.fd = -1;
    packet.len = -EINVAL;
    if (sock < 0 || out == NULL || cap == 0) {
        return packet;
    }
    uint8_t header[4];
    size_t header_got = 0;
    int received_fd = -1;
    while (header_got < 4) {
        uint8_t control[CMSG_SPACE(sizeof(int)) + 64];
        memset(control, 0, sizeof(control));
        struct iovec iov;
        iov.iov_base = header + header_got;
        iov.iov_len = 4 - header_got;
        struct msghdr msg;
        memset(&msg, 0, sizeof(msg));
        msg.msg_iov = &iov;
        msg.msg_iovlen = 1;
        msg.msg_control = control;
        msg.msg_controllen = sizeof(control);
        ssize_t got = recvmsg(sock, &msg, 0);
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            packet.fd = -1;
            packet.len = -(int64_t)errno;
            return packet;
        }
        if (got == 0) {
            packet.fd = -1;
            packet.len = 0;
            return packet;
        }
        if (msg.msg_flags & MSG_CTRUNC) {
            if (received_fd >= 0) {
                (void)close(received_fd);
            }
            packet.fd = -1;
            packet.len = -(int64_t)EMSGSIZE;
            return packet;
        }
        for (struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg);
             cmsg != NULL;
             cmsg = CMSG_NXTHDR(&msg, cmsg)) {
            if (cmsg->cmsg_level != SOL_SOCKET || cmsg->cmsg_type != SCM_RIGHTS) {
                continue;
            }
            size_t payload = cmsg->cmsg_len - CMSG_LEN(0);
            size_t count = payload / sizeof(int);
            for (size_t i = 0; i < count; i += 1) {
                int fd = -1;
                memcpy(&fd, CMSG_DATA(cmsg) + i * sizeof(int), sizeof(int));
                if (fd < 0 || fd > 1000000) {
                    continue;
                }
                if (received_fd < 0 && i == 0) {
                    received_fd = fd;
                } else {
                    (void)close(fd);
                }
            }
        }
        header_got += (size_t)got;
    }
    uint32_t payload_len = (uint32_t)header[0]
        | ((uint32_t)header[1] << 8)
        | ((uint32_t)header[2] << 16)
        | ((uint32_t)header[3] << 24);
    if ((size_t)payload_len > cap) {
        if (received_fd >= 0) {
            (void)close(received_fd);
        }
        packet.fd = -1;
        packet.len = -(int64_t)EMSGSIZE;
        return packet;
    }
    size_t filled = 0;
    while (filled < (size_t)payload_len) {
        ssize_t more = read(sock, out + filled, (size_t)payload_len - filled);
        if (more < 0) {
            if (errno == EINTR) {
                continue;
            }
            if (received_fd >= 0) {
                (void)close(received_fd);
            }
            packet.fd = -1;
            packet.len = -(int64_t)errno;
            return packet;
        }
        if (more == 0) {
            if (received_fd >= 0) {
                (void)close(received_fd);
            }
            packet.fd = -1;
            packet.len = 0;
            return packet;
        }
        filled += (size_t)more;
    }
    if (received_fd >= 0) {
        if (ae_ipc_fd_set_cloexec(received_fd) != 0) {
            int saved = errno;
            (void)close(received_fd);
            packet.fd = -1;
            packet.len = -(int64_t)saved;
            return packet;
        }
    }
    packet.fd = received_fd;
    packet.len = (int64_t)payload_len;
    return packet;
}

int32_t ae_ipc_close_fd(int32_t fd) {
    if (fd < 0) {
        return -EBADF;
    }
    return close(fd) == 0 ? 0 : -errno;
}

int32_t ae_ipc_dup_fd(int32_t fd) {
    if (fd < 0) {
        return -EBADF;
    }
    int duped = fcntl(fd, F_DUPFD_CLOEXEC, 0);
    if (duped < 0) {
        return -errno;
    }
    return duped;
}

int32_t ae_ipc_fd_set_cloexec_public(int32_t fd, int32_t on) {
    if (fd < 0) {
        return -EBADF;
    }
    int flags = fcntl(fd, F_GETFD);
    if (flags < 0) {
        return -errno;
    }
    int next = on != 0 ? (flags | FD_CLOEXEC) : (flags & ~FD_CLOEXEC);
    return fcntl(fd, F_SETFD, next) == 0 ? 0 : -errno;
}

int32_t ae_ipc_fd_set_nonblocking(int32_t fd, int32_t on) {
    if (fd < 0) {
        return -EBADF;
    }
    int flags = fcntl(fd, F_GETFL);
    if (flags < 0) {
        return -errno;
    }
    int next = on != 0 ? (flags | O_NONBLOCK) : (flags & ~O_NONBLOCK);
    return fcntl(fd, F_SETFL, next) == 0 ? 0 : -errno;
}

int32_t ae_ipc_fd_read_some(int32_t fd, uint8_t *out, size_t cap) {
    if (fd < 0 || out == NULL || cap == 0) {
        return -EINVAL;
    }
    for (;;) {
        ssize_t got = read(fd, out, cap);
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -errno;
        }
        if (got > (ssize_t)INT32_MAX) {
            return -EOVERFLOW;
        }
        return (int32_t)got;
    }
}

int64_t ae_ipc_fd_write_all(int32_t fd, const uint8_t *data, size_t len) {
    if (fd < 0 || (data == NULL && len != 0)) {
        return -EINVAL;
    }
    size_t done = 0;
    while (done < len) {
        ssize_t wrote = write(fd, data + done, len - done);
        if (wrote < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -(int64_t)errno;
        }
        if (wrote == 0) {
            return -EPIPE;
        }
        done += (size_t)wrote;
    }
    return (int64_t)len;
}

static struct timeval ae_ipc_timeval_from_ns(int64_t ns) {
    struct timeval tv;
    if (ns <= 0) {
        tv.tv_sec = 0;
        tv.tv_usec = 0;
        return tv;
    }
    tv.tv_sec = (time_t)(ns / 1000000000LL);
    tv.tv_usec = (suseconds_t)((ns % 1000000000LL) / 1000LL);
    if (tv.tv_sec == 0 && tv.tv_usec == 0) {
        tv.tv_usec = 1;
    }
    return tv;
}

int32_t ae_ipc_fd_set_timeouts(int32_t fd, int64_t read_ns, int64_t write_ns) {
    if (fd < 0 || read_ns < 0 || write_ns < 0) {
        return -EINVAL;
    }
    struct timeval rt = ae_ipc_timeval_from_ns(read_ns);
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &rt, sizeof(rt)) != 0) {
        if (errno != EINVAL) {
            return -errno;
        }
    }
    struct timeval wt = ae_ipc_timeval_from_ns(write_ns);
    if (setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &wt, sizeof(wt)) != 0) {
        if (errno != EINVAL) {
            return -errno;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Real OS process supervision (fork/exec, SIGKILL, waitpid)
// ---------------------------------------------------------------------------

int32_t ae_ipc_fork(void) {
    pid_t pid = fork();
    if (pid < 0) {
        return -errno;
    }
    return (int32_t)pid;
}

int32_t ae_ipc_exit(int32_t code) {
    _exit((int)code);
    return 0;
}

static int ae_ipc_parse_blob(
    const uint8_t *blob,
    size_t len,
    char ***out_vec,
    size_t *out_count
) {
    *out_vec = NULL;
    *out_count = 0;
    if (blob == NULL || len == 0) {
        return 0;
    }
    if (blob[len - 1] != 0) {
        return -EINVAL;
    }
    size_t count = 0;
    for (size_t i = 0; i < len; i += 1) {
        if (blob[i] == 0) {
            count += 1;
        }
    }
    if (count == 0 || count > 4096) {
        return -EINVAL;
    }
    char **vec = (char **)calloc(count + 1, sizeof(char *));
    if (vec == NULL) {
        return -ENOMEM;
    }
    size_t idx = 0;
    size_t start = 0;
    for (size_t i = 0; i < len; i += 1) {
        if (blob[i] != 0) {
            continue;
        }
        if (i == start) {
            free(vec);
            return -EINVAL;
        }
        size_t part_len = i - start;
        char *part = (char *)malloc(part_len + 1);
        if (part == NULL) {
            for (size_t k = 0; k < idx; k += 1) {
                free(vec[k]);
            }
            free(vec);
            return -ENOMEM;
        }
        memcpy(part, blob + start, part_len);
        part[part_len] = 0;
        vec[idx] = part;
        idx += 1;
        start = i + 1;
    }
    *out_vec = vec;
    *out_count = idx;
    return 0;
}

static void ae_ipc_free_blob(char **vec, size_t count) {
    if (vec == NULL) {
        return;
    }
    for (size_t i = 0; i < count; i += 1) {
        free(vec[i]);
    }
    free(vec);
}

int64_t ae_ipc_spawn_process(
    const uint8_t *program,
    size_t program_len,
    const uint8_t *args,
    size_t args_len,
    const uint8_t *env,
    size_t env_len,
    int32_t inherit_fd
) {
    if (program == NULL || program_len == 0 || program_len > 4096) {
        return -EINVAL;
    }
    for (size_t i = 0; i < program_len; i += 1) {
        if (program[i] == 0) {
            return -EINVAL;
        }
    }
    char *program_text = (char *)malloc(program_len + 1);
    if (program_text == NULL) {
        return -ENOMEM;
    }
    memcpy(program_text, program, program_len);
    program_text[program_len] = 0;
    char **arg_vec = NULL;
    size_t arg_count = 0;
    int arg_rc = ae_ipc_parse_blob(args, args_len, &arg_vec, &arg_count);
    if (arg_rc != 0) {
        free(program_text);
        return (int64_t)arg_rc;
    }
    char **env_vec = NULL;
    size_t env_count = 0;
    int env_rc = ae_ipc_parse_blob(env, env_len, &env_vec, &env_count);
    if (env_rc != 0) {
        ae_ipc_free_blob(arg_vec, arg_count);
        free(program_text);
        return (int64_t)env_rc;
    }
    char **argv = (char **)calloc(arg_count + 2, sizeof(char *));
    if (argv == NULL) {
        ae_ipc_free_blob(arg_vec, arg_count);
        ae_ipc_free_blob(env_vec, env_count);
        free(program_text);
        return -ENOMEM;
    }
    argv[0] = program_text;
    for (size_t i = 0; i < arg_count; i += 1) {
        argv[i + 1] = arg_vec[i];
    }
    argv[arg_count + 1] = NULL;
    pid_t pid = fork();
    if (pid < 0) {
        int saved = errno;
        free(argv);
        ae_ipc_free_blob(arg_vec, arg_count);
        ae_ipc_free_blob(env_vec, env_count);
        free(program_text);
        return -(int64_t)saved;
    }
    if (pid == 0) {
        (void)setpgid(0, 0);
        if (inherit_fd >= 0) {
            if (inherit_fd != 3) {
                if (dup2(inherit_fd, 3) != 0) {
                    _exit(127);
                }
            }
            (void)fcntl(3, F_SETFD, 0);
        }
        if (env_len > 0) {
            (void)execve(program_text, argv, env_vec);
        } else {
            (void)execve(program_text, argv, environ);
        }
        _exit(127);
    }
    free(argv);
    ae_ipc_free_blob(arg_vec, arg_count);
    ae_ipc_free_blob(env_vec, env_count);
    free(program_text);
    return (int64_t)pid;
}

int32_t ae_ipc_kill_process(int32_t pid, int32_t sig) {
    if (pid <= 0 || sig < 0) {
        return -EINVAL;
    }
    if (kill((pid_t)pid, sig) != 0) {
        return -errno;
    }
    return 0;
}

int32_t ae_ipc_wait_process(int32_t pid, int32_t block, int32_t *status) {
    if (pid <= 0 || status == NULL) {
        return -EINVAL;
    }
    int raw_status = 0;
    int options = block != 0 ? 0 : WNOHANG;
    for (;;) {
        pid_t got = waitpid((pid_t)pid, &raw_status, options);
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -errno;
        }
        if (got == 0) {
            return 1;
        }
        *status = raw_status;
        return 0;
    }
}

int32_t ae_ipc_process_terminated_status(int32_t status) {
    return WIFEXITED(status) || WIFSIGNALED(status) ? 1 : 0;
}

int32_t ae_ipc_process_exit_code(int32_t status) {
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return -1;
}

int32_t ae_ipc_process_term_signal(int32_t status) {
    if (WIFSIGNALED(status)) {
        return WTERMSIG(status);
    }
    return 0;
}

int32_t ae_ipc_process_alive(int32_t pid) {
    if (pid <= 0) {
        return 0;
    }
    if (kill((pid_t)pid, 0) == 0) {
        return 1;
    }
    return errno == EPERM ? 1 : 0;
}

#else

int32_t ae_ipc_memfd_available(void) { return 0; }

#include <stdint.h>
int64_t ae_ipc_shm_create(const uint8_t *n, size_t l, uint64_t s, int32_t m) {
    (void)n; (void)l; (void)s; (void)m; return -95;
}
int64_t ae_ipc_shm_open(const uint8_t *n, size_t l, int32_t w) {
    (void)n; (void)l; (void)w; return -95;
}
int64_t ae_ipc_shm_write(uint64_t h, uint64_t o, const uint8_t *d, size_t l) {
    (void)h; (void)o; (void)d; (void)l; return -95;
}
int64_t ae_ipc_shm_read(uint64_t h, uint64_t o, uint8_t *d, size_t l) {
    (void)h; (void)o; (void)d; (void)l; return -95;
}
int64_t ae_ipc_shm_size(uint64_t h) { (void)h; return -95; }
int32_t ae_ipc_shm_resize(uint64_t h, uint64_t s) { (void)h; (void)s; return -95; }
int32_t ae_ipc_shm_seal(uint64_t h, int32_t b) { (void)h; (void)b; return -95; }
int32_t ae_ipc_shm_seals(uint64_t h) { (void)h; return -95; }
int32_t ae_ipc_shm_unlink(const uint8_t *n, size_t l) { (void)n; (void)l; return -95; }
int32_t ae_ipc_shm_close(uint64_t h) { (void)h; return -95; }
int32_t ae_ipc_fd_set_timeouts(int32_t fd, int64_t r, int64_t w) { (void)fd; (void)r; (void)w; return -95; }

#endif
