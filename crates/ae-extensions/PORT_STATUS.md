# ae-extensions Blood port — status

Blood 0.0.26 edition of the Rust crate `crates/ae-extensions` (namespace
`ae.extensions`), matching upstream Rust Aux Engine commit `80d9660b`
(`c9ea729c5`). All public Rust items are exposed in the flat `ae.extensions`
namespace.

## Module map

| Rust source | Blood source | Status |
|---|---|---|
| `src/lib.rs` | `lib.blood` | `CRATE_NAME` marker and package documentation; public items live in the flat `ae.extensions` namespace. |
| `src/error.rs` | `error.blood` | Complete: `ExtensionError` includes `InvalidContentScript`, `DuplicateContentScript`, and `InvalidManifest` alongside the existing variants and `std.Show`. |
| `src/match_pattern.rs` | `match_pattern.blood` | Complete: `PatternScheme`, `HostPattern`, `MatchPattern::parse`/`matches`, display formatting, `*`/`http`/`https`/`file`/`ftp`/`<all_urls>` schemes, subdomain hosts, port/userinfo rejection, fragment stripping, glob path matching; 2 Rust tests ported. |
| `src/content_script.rs` | `content_script.blood` | Complete: `MAX_CONTENT_SCRIPT_BYTES`, `RunAt`, `ContentScript` validation/matching (`exclude_matches`, `all_frames`, `match_about_blank`), `InjectedScript`, `ContentScriptRegistry` registration/duplicate detection and stable `run_at`-ordered planning; 2 Rust tests ported. |
| `src/manifest.rs` | `manifest.blood` | Complete: `Manifest`, `parse_manifest` for MV2/MV3 (`manifest_version`, `name`, `version`, `permissions`, `host_permissions`, `background.service_worker` / `background.scripts`, `action` / `browser_action`, `content_scripts`), validation and `register_content_scripts`; 2 Rust tests ported. |
| `src/messaging.rs` | `messaging.blood` | Complete: `MAX_RUNTIME_MESSAGE_BYTES`, `SenderContext`, `MessageSender`, `MessageError`, `send_runtime_message`; `ExtensionHost.on_message` evaluates the real `ae.js.vm` realm with an engine-stamped sender object; 1 Rust test ported. |
| `src/storage.rs` | `storage.blood` | Complete: `StorageArea` quotas (`local`/`session` 10 MiB, `sync` 102,400 bytes / 8,192 per item / 512 items), `StorageError`, per-extension `ExtensionStorage` with atomic quota-validated writes, get/remove/clear/keys/usage_bytes; 1 Rust test ported. |
| `src/rules.rs` | `rules.blood` | Complete: existing declarative matching plus `RuleCondition` (`requestDomains`, `excludedRequestDomains`, `initiatorDomains`), `DeclarativeRule.with_*` builders, `applies_with_context`, host/domain parsing; 1 new Rust test ported (7 total). |
| `src/gate.rs` | `gate.blood` | Complete: `RequestContext` and `FilterEngine.intercept_with_context` routing domain conditions to declarative rules while preserving listener precedence; 4 Rust tests ported plus 1 added context integration test. |
| `src/host.rs` | `host.blood` | Complete: `ExtensionId` gains `Ord`, `ExtensionHost.on_message` added using `js_string` and the isolated realm; 3 Rust tests ported. |
| `src/native.rs` | `native.blood` | Complete: `MAX_BROWSER_TO_HOST_MESSAGE_BYTES`, `NativeMessageError.InvalidUtf8`, `encode_json_message`, `decode_json_message`; 1 new Rust test ported (4 total). |
| `src/storage.rs` (JSON values) | — | Storage values remain opaque serialized strings as upstream; caller owns JSON encoding. |

## Blood adaptations

- **JSON parsing uses `std.json`.** Upstream `manifest.rs` depends on
  `serde_json::Value`; Blood has no external crate dependencies here, so
  manifest parsing uses the standard-library strict RFC 8259
  `std.json.Cursor` (`next_doc`, `get_field`, `kind`, `as_*`, `next_elem`). No
  `package.blood` dependency was added and the Rust tree was not modified.
- **Flat namespace.** Rust modules become files in `namespace ae.extensions`
  with module-prefixed private helpers; all public names match upstream.
- **Display / errors.** Rust `Display`/`std::error::Error` map to `std.Show`;
  error enums retain the upstream variant names and payloads (lengths are
  `u64`).
- **Native I/O.** Blood has no generic `std::io::{Read, Write}`; the existing
  `FrameCursor` / `std.bytes.Bytes` in-memory codec adaptation is retained.
  JSON frame functions operate on those byte buffers.
- **Messaging sender ownership.** `MessageSender` owns its `ExtensionId`; the
  engine stamps `id`, `context`, `url`, `frameId`, and `isTopFrame` into the
  JS sender object and rejects mismatched extensions before evaluation.
- **Content scripts.** As in upstream, the crate plans isolated-world
  injections (`InjectedScript` with `isolated_world = true`); actual DOM
  execution is the embedding shell's responsibility and upstream does not
  implement it in this crate either.

## Verification

- `blood check crates/ae-extensions` — ok
- `blood lint crates/ae-extensions` — exit 0; only the two upstream-shaped
  public-API `bool_param_flag` advice notes on `ContentScript.matches_url` and
  `ContentScriptRegistry.plan` (matched bool flags from the Rust signature).
- `blood test crates/ae-extensions` — 27 picked / 27 passed / 0 failed /
  0 skipped / 0 refused (26 upstream Rust tests including the 10 new tests in
  `80d9660b`, plus 1 added Blood integration test for
  `intercept_with_context`).
- `blood check` (workspace) — ok

## Remaining gaps

No known functional gaps relative to upstream Rust `crates/ae-extensions` at
`80d9660b`: all 12 changed/new Rust files and all 10 new Rust tests are
represented. As upstream states, CRX archive signature verification is not
implemented, and this crate does not claim uBlock Origin, 1Password, React
`DevTools`, or Vimium load or pass.
