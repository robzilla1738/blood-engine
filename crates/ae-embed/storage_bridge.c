// Minimal POSIX process-supervision C bridge for the ae-embed storage child.
// Blood has no unsafe; fork/socketpair/kill/waitpid and socket I/O live here
// behind bounded integer entry points. Every operation returns the POSIX
// result or -errno.

#if defined(__linux__)
#define _GNU_SOURCE
#elif defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int32_t ae_embed_storage_socketpair(int32_t *a, int32_t *b) {
    if (a == NULL || b == NULL) {
        return -EINVAL;
    }
    int sv[2] = { -1, -1 };
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) {
        return -errno;
    }
    for (int i = 0; i < 2; i += 1) {
        int flags = fcntl(sv[i], F_GETFD);
        if (flags >= 0) {
            (void)fcntl(sv[i], F_SETFD, flags | FD_CLOEXEC);
        }
#if defined(SO_NOSIGPIPE)
        int one = 1;
        (void)setsockopt(sv[i], SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one));
#endif
    }
    *a = sv[0];
    *b = sv[1];
    return 0;
}

int32_t ae_embed_storage_close_fd(int32_t fd) {
    if (fd < 0) {
        return -EBADF;
    }
    return close(fd) == 0 ? 0 : -errno;
}

int32_t ae_embed_storage_fd_read_some(int32_t fd, uint8_t *out, size_t cap) {
    if (fd < 0 || out == NULL || cap == 0) {
        return -EINVAL;
    }
    for (;;) {
        ssize_t got = recv(fd, out, cap, 0);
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

int64_t ae_embed_storage_fd_write_all(int32_t fd, const uint8_t *data, size_t len) {
    if (fd < 0 || (data == NULL && len != 0)) {
        return -EINVAL;
    }
    int flags = 0;
#if defined(MSG_NOSIGNAL)
    flags |= MSG_NOSIGNAL;
#endif
    size_t done = 0;
    while (done < len) {
        ssize_t wrote = send(fd, data + done, len - done, flags);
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

int32_t ae_embed_storage_fork(void) {
    pid_t pid = fork();
    if (pid < 0) {
        return -errno;
    }
    return (int32_t)pid;
}

int32_t ae_embed_storage_exit(int32_t code) {
    _exit((int)code);
    return 0;
}

int32_t ae_embed_storage_kill(int32_t pid, int32_t sig) {
    if (pid <= 0 || sig < 0) {
        return -EINVAL;
    }
    return kill((pid_t)pid, sig) == 0 ? 0 : -errno;
}

int32_t ae_embed_storage_wait(int32_t pid, int32_t block, int32_t *status) {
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
