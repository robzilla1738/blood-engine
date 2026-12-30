# ae-sandbox Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-sandbox`
(namespace `ae.sandbox`).

- Sandbox profiles, Seatbelt policy, Linux restriction records
  (`isolated_namespaces`, `seccomp`, `landlock`, Wayland display), display
  server detection, Wayland socket candidates, sandboxed child spawn, and error
  formatting match the Rust reference. `Namespace` static slices are represented
  by the copyable `NamespaceList` value.
- 10 tests: all 6 Rust reference tests plus profile-environment mapping, error
  display text, environment-driven Wayland candidates, and exhaustive policy
  model coverage for every profile and namespace-list accessor.
- Scope limit preserved: Linux kernel enforcement remains
  `PR_SET_NO_NEW_PRIVS` only; namespace/seccomp/Landlock records are the staged
  policy contract.
