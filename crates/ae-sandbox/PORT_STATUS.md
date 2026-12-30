# ae-sandbox Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-sandbox`
(namespace `ae.sandbox`).

- Sandbox profiles, Seatbelt policy, Linux restriction records
  (`isolated_namespaces`, `seccomp`, `landlock`, Wayland display), display
  server detection, Wayland socket candidates, sandboxed child spawn, and error
  formatting match the Rust reference. `Namespace` static slices are represented
  by the copyable `NamespaceList` value.
- 16 tests: all 6 Rust reference tests plus profile-environment mapping, error
  display text, environment-driven Wayland candidates, exhaustive policy model
  coverage for every profile and namespace-list accessor, pure seccomp/Landlock
  policy-plan mapping, Landlock path encoding, Linux error formatting, and
  non-Linux stub/unavailable behavior.

## Linux kernel enforcement (opt-in)

`sandbox_bridge.c` is the new C/FFI bridge for real Linux kernel enforcement,
behind the distinct `LinuxSandboxFfi` extern service:

- `apply_linux_seccomp(profile)`: builds a seccomp-BPF deny-list program and
  installs it with `prctl(PR_SET_NO_NEW_PRIVS)` then
  `prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &prog)`. The filter checks the
  audit architecture (x86_64 / aarch64), blocks the x86_64 x32 syscall range,
  returns `SECCOMP_RET_ERRNO | EPERM` for forbidden categories, and allows the
  baseline runtime syscalls at the final `SECCOMP_RET_ALLOW`. Policy mapping:
  `.Strict` denies Network + Exec + KernelAttack categories; `.NetworkBroker`
  allows socket calls and denies Exec + KernelAttack; `.DisplayBroker` allows
  only `AF_UNIX` sockets and denies Exec + KernelAttack. Pure planning mirrors
  are `seccomp_policy_plan` / `SeccompPolicyPlan`.
- `apply_linux_landlock(profile, paths)`: probes the Landlock ABI with
  `landlock_create_ruleset(NULL, 0, LANDLOCK_CREATE_RULESET_VERSION)` and uses
  raw syscalls (`landlock_create_ruleset`, `landlock_add_rule`,
  `landlock_restrict_self`, syscall numbers 444/445/446 on x86_64/aarch64 with
  `<sys/syscall.h>` preference), setting `PR_SET_NO_NEW_PRIVS` first.
  `.NoFilesystem` installs an empty-rule ruleset over all ABI-supported FS
  rights; `.PartitionReadWrite` (Storage) adds `PATH_BENEATH` read/write rules
  for the NUL-terminated path blob, excluding execute, device-node, socket-node,
  and device-ioctl rights. Missing kernel support (`ENOSYS`/`EOPNOTSUPP`)
  becomes typed `LinuxSandboxError.Unavailable`; malformed input becomes
  `Invalid`; other kernel refusals become `KernelRejected(errno, message)`.
  Pure planning mirrors are `landlock_policy_plan` / `LandlockPolicyPlan`.
- `apply_linux_kernel_sandbox(profile, paths)`: full Linux sequence, Landlock
  first then seccomp. On non-Linux hosts the three safe APIs return
  `LinuxSandboxError.Unavailable` without touching the service; C stubs compile
  with `errno = ENOSYS` and return -1.
- Existing `apply_current_process_sandbox` and `spawn_sandboxed_child` remain
  on `OsSandbox` with unchanged behavior (macOS Seatbelt `sandbox_init` /
  `sandbox_free_error`; Linux `PR_SET_NO_NEW_PRIVS` only), so existing callers
  need no manifest change.
- Capability requirements for opt-in callers: `Dep { name: "ae-sandbox",
  allow_ffi: true }` (or workspace grant), the two new C symbols
  (`ae_sandbox_linux_seccomp_apply`, `ae_sandbox_linux_landlock_apply`) in the
  dependent root's `Ffi.symbols`, and a test/program root
  `provide { LinuxSandboxFfi } { ... }`.

### Verification split

Compiled and verified here:

- `clang -std=c11 -Wall -Wextra -Werror -c sandbox_bridge.c` on macOS arm64
  (non-Linux stub path) is clean.
- `zig cc -target x86_64-linux-gnu` and `zig cc -target aarch64-linux-gnu`
  with `-std=c11 -Wall -Wextra -Werror -c sandbox_bridge.c` are clean.
- `blood check crates/ae-sandbox`, `blood test crates/ae-sandbox` (16/16),
  `blood lint crates/ae-sandbox` (0 findings), and workspace `blood check` are
  clean.
- On macOS the tests link the real bridge and exercise the C stub (`ENOSYS`
  from both apply entry points) plus the typed `Unavailable` path; no seccomp
  or Landlock syscall is called on macOS.
- **Cross-target Blood link verification (macOS arm64 → Linux):** a Blood probe
  package depending on `ae-sandbox` with `allow_ffi: true`, the two bridge
  symbols in `Ffi.symbols`, and a root `provide { ae.sandbox.LinuxSandboxFfi }`
  was built through `BLOOD_CC` zig wrappers to `x86_64-unknown-linux-gnu` and
  `aarch64-unknown-linux-gnu`: both linked as dynamic ELF executables with
  `sandbox_bridge.c` compiled by Blood for the Linux target. (Plain
  `blood build --target ...` needs a Linux glibc sysroot plus the wrapper flag
  translations documented in `crates/ae-gpu/PORT_STATUS.md`.)

Live-verified on Linux (Docker Desktop arm64 container, LinuxKit kernel
6.12.76, Debian trixie, running the cross-built aarch64 ELF probe):

- `apply_linux_seccomp(SandboxProfile.Renderer)` returned `Ok(())` on the live
  kernel; a following libc `socket(AF_INET, SOCK_STREAM, 0)` failed with
  `EPERM` (errno 1), confirming the installed seccomp-BPF filter denies the
  Network category while the process can still report the result and exit.
- `apply_linux_landlock(SandboxProfile.Renderer, [])` (`.NoFilesystem`)
  returned `Ok(())`; `apply_linux_landlock(SandboxProfile.Storage, ["/tmp"])`
  (`.PartitionReadWrite`) returned `Ok(())`, exercising the Landlock ABI probe,
  ruleset creation, PATH_BENEATH rule add, and `restrict_self`.

Still live-unverified:

- Native x86_64 Linux runtime behavior: the x86_64 ELF probe was executed only
  under Docker's qemu emulation, where `prctl(PR_SET_SECCOMP, ...)` itself
  returned `EINVAL` even for a trivial allow filter (emulator limitation, not
  a bridge rejection). aarch64 runtime above is native.
- `NetworkBroker` and `DisplayBroker` filter categories at runtime (only the
  `Strict` deny filter and socket denial were live-exercised).
- Kernel-side `ENOSYS`/`EOPNOTSUPP` Landlock paths (the test kernel supports
  Landlock; those branches are covered by policy/error-mapping tests only).

### Remaining gaps

- Linux namespace isolation (`CLONE_NEWUSER`, `CLONE_NEWNS`, `CLONE_NEWNET`,
  `CLONE_NEWPID`) remains a policy model only; no namespace syscalls are issued
  (live-verified seccomp/Landlock do not change this; namespace records are
  still descriptive).
- The seccomp filter is a documented deny-list over capability categories;
  NetworkBroker does not yet filter socket domains/addresses by argument, and
  DisplayBroker only restricts `socket`/`socketpair` to `AF_UNIX`.
- Landlock network/scoping rules (ABI 4+ `handled_access_net` / `scoped`) are
  not installed; seccomp handles network categories instead.
- Storage partition paths are caller-supplied (`apply_linux_landlock` /
  `apply_linux_kernel_sandbox`); no automatic broker directory discovery.
- `apply_current_process_sandbox` still applies only `PR_SET_NO_NEW_PRIVS` on
  Linux; callers must opt into `apply_linux_kernel_sandbox` to enforce the
  staged seccomp/Landlock policy.
