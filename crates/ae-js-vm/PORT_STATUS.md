# ae-js-vm Blood port — module status

This package is the Blood edition of the Rust crate `crates/ae-js-vm`. It uses
the Blood 0.0.26 arena representation (typed `JsValue` enum, `Vec` arenas for
objects/strings/environments/functions, no `unsafe`) in place of the Rust
NaN-boxed value words and moving `ae-gc` capabilities. The public host-facing
types (`VmError`, `EvalOutcome`, `Realm`, `RealmSnapshot`, `ConsoleHost`,
`FetchHost`, `DomHost`, `WebStorageHost`, `FrameLayout`, `BigInt`, etc.) and the
implemented semantics are exposed from namespace `ae.js.vm`.

## Direct module ports

| Rust source | Blood source | Status |
|---|---|---|
| `bigint.rs` | `bigint.blood` | Complete, 2 ported tests pass; BigInt equality now compares mathematical values |
| `buffer.rs` | `buffer.blood` | Complete, 2 ported tests pass; arena ArrayBuffer/TypedArray/DataView storage lives in `exec/typed_array.blood` |
| `date.rs` | `date.blood` | Complete (TZif parsing and timezone arithmetic; env/fs zone loading uses explicit `needs` and zero-arg UTC fallback) |
| `frame.rs` | `frame.blood` | `FrameLayout`, `FrameError`, constants, and `Registers` ported; 4 layout/value tests pass; GC-edge/VM-coupled tests adapted to arena registers |
| `module_rec.rs` | `module_rec.blood` | Complete including RFC 8259 JSON validator and path resolution; no Rust tests |
| `regex_cache.rs` | `regex_cache.blood` | Complete, owned `RegExp` clones in place of `Rc` |
| `value.rs` | `value.blood` | Complete, no Rust tests; `exec.blood` adds symbol-key encoded property keys |
| `lib.rs` (host data types and `resolve_module_specifier`) | `lib.blood`, `hosts.blood` | Host enums/structs, `ClientRect`/layout types, `WebStorageHost`, `DomHost` (all 200 methods with default bodies), `resolve_module_specifier` ported; integration tests partially ported in `lib_tests.blood` and extended tests |
| `exec/console.rs` | `exec/console.blood`, `native.blood` | Formatters, `ConsoleLevel`, `ConsoleRecord`, `ConsoleHost`; `console.log/info/warn/error/debug/assert/count/countReset/time/timeLog/timeEnd/trace` format and capture records in `Interp.console_records`, drained by `Realm.take_console_records` / `Realm.console_records`; trait-object sink delivery remains impossible in Blood 0.0.26 |
| `exec/fetch_api.rs` | `exec/fetch_api.blood` | `HostFetchRequest`, `HostFetchResponse`, `FetchHost`, `HeaderList` ported; full fetch DTO/stream integration is an arena gap |
| `exec/timers.rs` | `exec/timers.blood` | `TimerOutcome`, pump limit, delay conversions ported; timer queue + `Realm.run_due_timers`/`next_timer_deadline` implemented in `exec.blood` |
| `exec/dom_event.rs` | `exec/dom_event.blood` | `HostMouseEvent` ported; full DOM event dispatch is an arena gap |
| `exec/jit/mod.rs` | `exec/jit.blood` | `OsrConfig`, `Unsupported`, `DeoptReason`, report/record types, `LoopCompiler`/`LoopRequest`/`LoopCompile`, `JitState` ported; Blood has no trait objects, so executable compiler hooks are recorded but loops remain interpreted |
| `exec/text_codec.rs` | `exec/text_codec.blood` | `TextEncoder`/`TextDecoder` implemented over `ae.encoding` (labels, BOM, fatal errors, streaming replay, `encodeInto` into Uint8Array views); all 6 Rust tests ported and passing |
| `exec/structured_clone.rs` | `exec/structured_clone.blood` | Arena `structuredClone` plus Date/RegExp/boxed primitives/Error/Map/Set/ArrayBuffer/typed-array/DataView cloning and ArrayBuffer transfer; 10 existing tests plus extended coverage pass |
| `exec/web_url.rs` | `exec/web_url.blood` | Arena `URL`/`URLSearchParams` implementation + all 9 ported tests pass over `ae.url`; `Symbol.iterator` key now uses the well-known symbol |
| `exec/web_storage.rs` | `exec/web_storage.blood` | UTF-16 key/value bridges, error mapping, generic `WebStorageHost` wrappers, `Storage` interface, and `install_web_storage` globals (`localStorage`/`sessionStorage`) backed by an arena property map; host persistence/quota/broadcast cannot be stored as a Blood trait object |
| `exec/collections.rs` (Rust core collections) | `exec/collections.blood` | `Map`, `Set`, `WeakMap`, `WeakSet` constructors/methods, live insertion-order iterators, `getOrInsert`, `getOrInsertComputed`, weak-key validation with registered-symbol rejection, and live `forEach` semantics implemented and tested |
| `exec/typed_array.rs`-class semantics | `exec/typed_array.blood` | `ArrayBuffer`/`SharedArrayBuffer`/11 typed arrays/`DataView`/`Atomics` basic operations, endianness, BigInt elements, resize/transfer, `Uint8Clamped` rounding, sort/map/filter/reduce/find/index/copy/iterators implemented and tested |
| `exec/subtle_crypto.rs` | `exec/crypto.blood` | `crypto`/`crypto.subtle` brand checks, `digest` (SHA-1/256/384/512), HMAC `importKey`/`sign`/`verify`/`exportKey` over `ae.storage.crypto`; AES/ECC/RSA/deriveBits/deriveKey/getRandomValues/randomUUID remain gaps |
| `exec/abort.rs` | `exec/abort.blood` | `Event`, `DOMException` legacy constants/getters, `AbortController`, `AbortSignal.abort`/`any`/`timeout`, listener options (`once`, `signal`), event-handler `onabort`, dispatch/stop propagation, dependent-signal order implemented and tested |
| `exec/intl/*` JS wiring | `exec/intl.blood` | `Intl.getCanonicalLocales`, `Intl.Locale` (BCP 47 options/keywords), `Intl.PluralRules` (CLDR supplement + basic English cardinal/ordinal) wired over `intl/tag.blood` and `intl/cldr49`; full ICU-backed Intl objects remain gaps |
| `exec/promise.rs` | `native_promise.blood` | Basic Promise constructor/resolve/reject/then/catch/finally/all/race/allSettled/any and microtask drain; thenable adoption/species/async continuation internals simplified |
| `exec/perf_api.rs` | `exec/perf_api.blood` | `performance.now`/`timeOrigin` and `queueMicrotask` in `native.blood`/`exec.blood`; host clock injection uses a `fn() -> f64` pointer because closures cannot be stored capturing in Blood |
| `exec/wasm_api.rs` | — | WebAssembly JS API not implemented; `ae.wasm` is available as a dependency for a follow-up port |
| `exec/animation_frame.rs` | `exec/animation_frame.blood` | `requestAnimationFrame`/`cancelAnimationFrame` registry + `Realm.run_animation_frames`/`run_rendering_update` + 9 ported tests pass; layout observer settlement is an arena gap |
| `intl/digits.rs` | `intl/digits.blood` | Complete, 4 ported tests pass |
| `intl/tag.rs` | `intl/tag.blood` | BCP 47 validation/canonicalization + 3 ported tests pass (own lightweight `Locale` in place of ICU4X) |
| `intl/cldr49/data.rs` | `intl/cldr49/data.blood` | Generated CLDR 49 tables and plural rules translated |
| `intl/cldr49/mod.rs` | `intl/cldr49/mod.blood` | CLDR lookups + 5 ported tests pass |
| `exec/jit/property_cache.rs` | `exec/jit/property_cache.blood` | Inline property cache + 7 ported tests pass (arena object shapes in place of `JsCell.layout_id`) |
| `exec/custom_elements.rs` | `exec/custom_elements.blood` | Custom element name grammar/PCEN production + ported test; DOM host upgrade glue is an arena gap |
| `exec/dom_nodes_interfaces.rs` | `exec/dom_nodes_interfaces.blood` | `HTML_INTERFACES` table, `proto_root_for_tag`, custom-element name grammar + 2 ported tests; wrapper installation is an arena gap |
| `exec/css_style.rs` | `exec/css_style.blood` | Declaration model / serialization helpers + 2 ported tests; DOM style object glue is an arena gap |
| `exec/dom_exception.rs` | `exec/dom_exception.blood` | Legacy code table, 25 constants, arena error minting/name/message/code helpers; DOMException prototype host glue is an arena gap (now also wired in `exec/abort.blood` for JS `DOMException`) |
| `exec/dom_events_options.rs` | `exec/dom_events_options.blood` | `ListenerOptions`, option flattening, capture/removal normalization, default-passive rules ported |
| `exec/dom_traversal_filter.rs` | `exec/dom_traversal_filter.blood` | `NodeFilter` constants, `what_to_show_bit`, filter argument conversion/invocation ported |
| `exec/dom_nodes_namespaces.rs` | `exec/dom_nodes_namespaces.blood` | Namespace URI constants and generic `DomHost` locate/lookup/isDefaultNamespace algorithms ported |
| `exec/dom_nodes_equality.rs` | `exec/dom_nodes_equality.blood` | Iterative `isEqualNode` and element/attribute equality ported over generic `DomHost` |
| `exec/dom_parser.rs` | `exec/dom_parser.blood` | `SupportedType` table/validation and generic parse dispatch ported |
| `exec/dom_range_data.rs` | `exec/dom_range_data.blood` | `Text.splitText` brand check and `normalize`/`splitText` generic host wrappers ported |
| `exec/window_event.rs` | `exec/window_event.blood` | `WINDOW_TARGET_KEY` and `Window` receiver brand check ported; event listener dispatch is an arena gap |
| `exec/dom_events_target.rs` | `exec/dom_events_target.blood` | EventTarget registry-key grammar and key formatting ported; EventTarget/FileReader construction and dispatch is an arena gap |
| `exec/mutation_observer.rs` | `exec/mutation_observer.blood` | `MutationObserverInit` dictionary conversion and validation rules ported; observer host queue/wrappers are an arena gap |

## Core semantics extended in the arena interpreter

- **Values/symbols**: real Symbol primitives with descriptions, `Symbol.for` /
  `Symbol.keyFor`, well-known symbols (`iterator`, `asyncIterator`,
  `toStringTag`, `toPrimitive`, `species`, `hasInstance`, `isConcatSpreadable`,
  `match`, `matchAll`, `replace`, `search`, `split`, `disposables`), symbol-keyed
  properties via internal encoded keys, `Object.getOwnPropertySymbols`,
  `Object.keys`/JSON skipping symbols, boxed Symbol unwrapping, implicit
  Symbol-to-string TypeError.
- **Collections/iteration**: `Map`/`Set`/`WeakMap`/`WeakSet`; live iterators
  used by `for-of`, spread, `Array.from`, and `Map`/`Set` methods; array
  `keys`/`values`/`entries` iterators and `Array.prototype[Symbol.iterator]`;
  `Array.from` mapper/thisArg; string iteration remains UTF-16 code-unit based
  (matches existing ported surrogate tests).
- **RegExp**: `exec`/`test`/`String.match`/`matchAll`/`search`/`replace`/`split`
  with named groups, duplicate-name collapsing, `/d` indices and
  `indices.groups`, `$1`/`$<name>`/`$&`/`$``/`$'`/`$$` replacement expansion,
  replacement callbacks, global/sticky `lastIndex` lifecycle, canonical flags
  and escaped `source`, `RegExp` constructor with RegExp-like objects, and
  `String.prototype.matchAll` (iterable array result). `RegExp.prototype`
  itself has minimal observable shape; symbol method properties on the
  prototype are not installed.
- **Classes**: derived/base class fields via constructor `field_inits`,
  private names/methods/brand checks, `super()` construction, `super.prop`
  reads/writes/accessors/static methods, computed static key validation,
  `RunInitializers` for decorator initializers, and class-call TypeError.
- **Control flow/scoping**: function-local `var` bindings no longer leak to
  the global object; `ResolveNameRef` handles local declarative bindings;
  thrown exceptions unwind the environment saved on `Try` records; BigInt
  equality compares values.
- **Built-in arguments**: `toPrimitive` and `object_to_string` walk prototype
  methods and unwrap boxed primitives; `TextEncoder`/`TextDecoder`,
  `AbortController`/`AbortSignal`, `Intl.Locale`/`Intl.PluralRules`,
  `Storage` globals (in-memory), `Console` record capture, `crypto.subtle`
  digest/HMAC, typed-array/ArrayBuffer/DataView/SharedArrayBuffer/Atomics basic
  operations.

## Remaining arena gaps (not stubs — calls fail or surfaces are absent)

- **Generators and async functions**: `GeneratorStart`, `Yield`, `Yield*`,
  `Await`, async-frame continuations, and async-from-sync iteration are not
  implemented (`run_frame` falls through to the unsupported-opcode host
  failure). Promise microtask machinery exists, but async functions/generators
  do not yet use it.
- **Proxy/Reflect**: `Proxy` constructor/traps and `Reflect` namespace are
  absent; `structuredClone(new Proxy(...))` is rejected as a platform object.
- **Modules**: `Realm.eval_module`/`eval_modules` evaluate only the entry
  module source; live bindings, module linking/namespace objects, dynamic
  `import()`, `import.meta` (placeholder object), import attributes, top-level
  await, and `import defer`/source-phase modules are not implemented.
- **WebAssembly JS API**: `WebAssembly.validate/Module/Instance/Memory/Table/
  Global/compile/instantiate` are not wired; only the `ae.wasm` dependency is
  present.
- **WebCrypto remainder**: AES-GCM/CBC/CTR/KW, HKDF/PBKDF2 derive, ECDSA/RSA/
  Ed25519/X25519 keys and JWK wrapping, `getRandomValues`, and `randomUUID`
  are not wired. `subtle.digest` and HMAC `importKey/sign/verify/exportKey` are.
- **Storage host**: `Realm.install_web_storage` installs in-memory arena-backed
  `localStorage`/`sessionStorage`; the generic `WebStorageHost` callback table
  is not retained (Blood 0.0.26 has no trait objects), so embedder persistence,
  quota, transactions, and storage events are not delivered.
- **Console host**: records are captured on the realm and drained through
  `Realm.take_console_records`; `ConsoleHost` trait-object delivery is not
  possible, and `console.dir`/`table`/`group`/preview cycle formatting are
  partial.
- **Intl/Temporal**: only `Intl.getCanonicalLocales`, `Intl.Locale`,
  `Intl.PluralRules` are wired. `Intl.Collator`, `DateTimeFormat`,
  `DisplayNames`, `DurationFormat`, `ListFormat`, `NumberFormat`,
  `RelativeTimeFormat`, `Segmenter`, and all `Temporal.*` objects remain gaps;
  `Intl.PluralRules` ordinal rules are basic English-only.
- **DOM/platform**: native DOM wrappers (`Document`/`Node`/`Element`, events,
  ranges, observers, custom-element upgrade, forms, canvas, CSSOM, selection,
  shadow DOM, navigation), fetch/streams/Blob, Web Animations, Intl.NumberFormat,
  and full `window`/`document` globals remain arena gaps. `Event` and
  `DOMException` are installed for `AbortSignal` even without a DOM host.
- **JIT/GC**: tiering hooks remain metadata-only, `Realm.collect_*` are no-ops,
  and the Rust crate's moving-GC/safepoint/deopt tests are not ported.
- **Smaller semantics**: `Symbol.prototype` symbol-method installation on
  `RegExp.prototype`, `Array.prototype` species/length edge cases, async
  iterators, `WeakRef`/`FinalizationRegistry`, `ShadowRealm`, and full
  WebIDL/Intl locale data validation edge cases remain simplified.

## Deliberate Blood adaptations

- Arena ids replace `Gc<T>` handles; object equality compares arena ids, and
  snapshot/restore clones the arena state instead of serializing GC pages.
- `catch`/failure semantics use Blood `fails { Fail }`; thrown values cross
  frames as `Fail.Throw(JsValue)` and host failures as `Fail.Host(str)`.
- Strings are UTF-8 `str`; lone UTF-16 surrogate code units are represented by
  U+FFFD replacement where a JavaScript string would keep exact WTF-16 units;
  the ported JS string tests use sentinel scalar storage for lone surrogates.
  Symbol-keyed properties are encoded in the string-keyed property map with a
  NUL-prefixed internal key.
- Trait objects (`Box<dyn Host>`) are not available in Blood 0.0.26; host
  installers accept generic `H: Host` bounds and record capability installation
  or use in-memory arena state rather than storing a dynamic sink.
- `ae.gc.GcHeapStats` reports arena counts for `live_cells`; collection
  counters are zero because the arena tier has no moving collector.

## Verification snapshot

- `blood check crates/ae-js-vm` — ok
- `blood test crates/ae-js-vm` — 109 picked / 109 passed / 0 failed
- `blood check` (workspace) — ok
- Ported test coverage now includes bigint (2), buffer (2), frame layout (4),
  intl digits (4), intl tag (3), intl cldr49 (5), property cache (7), custom
  elements (1), dom nodes interfaces (2), css style (2), queueMicrotask (3),
  animation frames (9), structuredClone (10), web URL (9), lib integration
  assertions (14), collections/Symbol tests, typed-array/ArrayBuffer/DataView
  tests, TextEncoder/TextDecoder (all 6 Rust tests), AbortController/Signal
  tests, console tests, Intl Locale/PluralRules tests, crypto digest/HMAC
  tests, RegExp group/indices/replacement tests, class field/private/super
  tests, and array iterator/structured-clone extension tests.
