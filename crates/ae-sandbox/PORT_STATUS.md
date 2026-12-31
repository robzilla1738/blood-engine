# ae-sandbox Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-sandbox`
(namespace `ae.sandbox`) at Rust reference commit `80d9660b` (HOST-04/HOST-05,
STO-05).

## Ported behavior

- Per-role macOS Seatbelt profiles (`renderer`, `decoder`, `network`,
  `storage`, `gpu`, `extension-host`) embedded as constants matching the Rust
  `profiles/*.sb` text, `seatbelt_profile`, and `STRICT_SEATBELT_PROFILE`
  (alias of renderer). The shared profile validator
  (`validate_seatbelt_profile`), allow-rule counter, and scoped-profile renderer
  from `profile_policy.rs` are ported in `profile_policy.blood`, including
  comment/whitespace normalization, broad-rule rejection, exact `global-name`
  Mach filtering, and injection-character rejection for scoped subpaths.
- `SandboxScope`, `SANDBOX_RW_DIR_ENV`, `render_role_profile`,
  `validate_scoped_rw_dir`, `validate_extra_env`, and
  `spawn_sandboxed_child_with_scope`: only `Network` and `Storage` accept a
  scoped directory, `$HOME` and its ancestors are rejected (with canonical
  resolution), reserved/unsafe environment keys are rejected, and the existing
  `spawn_sandboxed_child` path remains unchanged in capability needs.
- `apply_current_process_sandbox(profile)` now applies the role-specific
  Seatbelt profile; `apply_current_process_sandbox_with_scope` renders and
  validates scoped profiles before `sandbox_init`.
- Host-side `FontBroker` (`font_broker.blood`) with canonical root confinement,
  traversal/symlink-escape denial, extension allowlist, 32 MiB size bound, and
  bounded depth font enumeration.
- Active self-test model (`SandboxSelfTest`, `run_sandbox_self_test`,
  `run_sandbox_self_test_for`) with macOS/Linux probes implemented in the C
  bridge, plus `exec_was_denied`, `is_sandbox_enforced`, and
  `ALLOW_UNSANDBOXED_WEB_FLAG`.
- Linux staged policy updated with the `Ipc` namespace
  (`ALL_NAMESPACES`=5, `NONET_NAMESPACES`=4), pure seccomp-BPF allowlist builder
  and evaluator for x86-64 and ARM64 (`linux_seccomp.blood`), and the pure
  `LinuxSandboxStatus` report model (`linux_status.blood`).
- Linux opt-in FFI bridge (`LinuxSandboxFfi`/`sandbox_bridge.c`):
  - `apply_linux_seccomp`: installs the reference allowlist filter
    (architecture check, `PROT_EXEC` mmap/mprotect denial, `clone3`->`ENOSYS`,
    in-process-thread-only `clone`, AF_UNIX-only display sockets, explicit
    EACCES filesystem denials, explicit EPERM process/network denials, sorted
    allowlist, kill-process default). `allow_fs` is passed for Storage so
    Landlock remains the filesystem gate.
  - `apply_linux_landlock`: ABI probe, handled-mask trimming, minimal
    partition read/write rights (no execute/device/FIFO/socket/symlink/ioctl
    rights), O_DIRECTORY open, typed errors.
  - `apply_linux_namespaces`: `unshare` with id-map writes, explicit fallback
    mode when unprivileged namespaces are denied, and PID-1 fork with
    `PR_SET_PDEATHSIG` and status forwarding.
  - `apply_linux_harden_self`: `PR_SET_DUMPABLE=0` and
    `PR_SET_NO_NEW_PRIVS=1`.
  - `apply_linux_kernel_sandbox`: namespaces -> harden -> Landlock -> seccomp.
- macOS C bridge applies dynamic validated Seatbelt profiles and implements the
  fork/ptrace/dynamic-code/Mach-lookup/POSIX-shm probes.

## Tests

30 Blood tests: all 6 original Rust reference tests (adapted for the Ipc
namespace), profile validator and scoped-profile tests, FontBroker tests,
seccomp-BPF evaluator tests covering both architectures and all roles,
namespace-mask and status-report tests, extra-env/home validation, and the
unsandboxed self-test report.

### Verification evidence

- `blood check crates/ae-sandbox`, `blood test crates/ae-sandbox` (30/30),
  `blood lint crates/ae-sandbox` (0 errors/warnings), workspace `blood check`.
- `clang -std=c11 -Wall -Wextra -Werror -c sandbox_bridge.c` on macOS arm64:
  clean; `zig cc -target x86_64-linux-gnu` and
  `zig cc -target aarch64-linux-gnu` with the same flags: clean.
- **Live Linux aarch64 Docker verification** (static musl probe compiled with
  `zig cc -target aarch64-linux-musl`): `harden_self` set dumpable=0 and
  no_new_privs=1; Strict denied socket/fork/ptrace/execve (`EPERM`),
  openat/getcwd (`EACCES`), mprotect PROT_EXEC (`EPERM`); NetworkBroker allowed
  AF_INET socket and denied execve/openat; DisplayBroker denied AF_INET,
  allowed AF_UNIX, denied bind; Landlock NoFilesystem denied `/etc/hosts`
  (`EACCES`); Storage Landlock+seccomp allowed a scoped file, denied outside
  openat and socket; namespaces fell back without privileges and entered full
  user/mount/net/pid/ipc isolation with PID-1 reaping under `--privileged`.
- **Live macOS Seatbelt verification** (clang probe over the C bridge, all six
  role profile files from 80d9660b): every role denied `/etc/hosts` and network
  connect, storage scope allowed writing only its scoped directory, Network
  allowed outbound connect (ECONNREFUSED), fork/Mach/posix-shm probes blocked,
  and Decoder dynamic-code probe blocked.
- Docker Desktop `linux/amd64` emulation lacks seccomp/Landlock support
  (a trivial allow-all seccomp filter returns `EINVAL` there and Landlock
  returns `ENOSYS`); x86-64 policy is covered by the pure BPF evaluator tests,
  and the C bridge compiles clean for x86_64 Linux.

## Remaining gaps

- `linux_sandbox_status()` is not exposed: only the pure status model and
  formatter are ported; the C bridge does not yet retain a per-process status
  snapshot query for Blood.
- The portable `apply_current_process_sandbox`/`spawn_sandboxed_child` keep
  their existing `OsSandbox` capability set; full Linux kernel enforcement is
  opt-in through `LinuxSandboxFfi` (`apply_linux_kernel_sandbox`) rather than
  automatically invoked by the portable path. Existing callers (ae-renderer)
  still use the portable macOS Seatbelt + Linux no_new_privs floor unless
  updated.
- No in-repo Blood integration test spawns itself as a sandboxed child
  (the Rust `tests/macos_roles.rs` pattern); live coverage above used external
  C probes.
- `is_sandbox_enforced()` mirrors 80d9660b (macOS only); Linux full enforcement
  remains gated on opt-in callers.

## T259 shareable sandbox spawn path

- `lib.blood`: `spawn_sandboxed_child_with_env` now obtains the inherited IPC
  descriptor pair from `ae.ipc.channel_pair_net_fds` (loopback TCP) instead
  of `std.sys.Unix.pair`, and `spawn_sandboxed_child*` declare
  `std.sys.Net` instead of `std.sys.Unix`. `OsSandbox` is declared a
  `shareable` extern service so `KernelSandbox` can be a shareable service
  invoked from the kernel's async spare worker. Process spawning, descriptor
  inheritance, sandbox profiles, and probes are unchanged.
- Test count unchanged: Blood `ae-sandbox` = **30** active tests vs Rust
  reference **21** test attributes in the 80d9660b tree.

## T262 FFI dependency wiring

- `package.blood`: `Dep { name: "ae-ipc", allow_ffi: true }` is set because
  `ae-ipc` now owns the POSIX shm/SCM_RIGHTS/process C bridge consumed by
  dependent packages. No sandbox behavior or test count changed (30 active
  tests vs Rust 21).
