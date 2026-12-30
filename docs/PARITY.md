# Parity and Known Gaps

Blood Engine 0.1.0 is a source-level port of Aux Engine. It preserves the Rust
reference's crate boundaries, public API naming, constants, error variants, and
ported unit/integration tests, but it is **not** binary-compatible with Rust
and it is **not** full browser conformance. This page gives the honest detail
behind the status labels in [STATUS.md](STATUS.md) and [CRATE_MAP.md](CRATE_MAP.md).

The Rust reference also documents engine-wide limits in
[`docs/STATUS.md`](https://github.com/robzilla1738/aux-engine/blob/main/docs/STATUS.md) (for example, no native Linux
ARM64 verification, pending conformance runs, and open roadmap nodes). Those
reference limits carry over unless noted here.

## ae-js-vm: the partial crate

`ae-js-vm` (`ae.js.vm`, 220 tests) is the only crate marked **Partial**. It
replaces Rust's NaN-boxed values and moving GC cells with a typed `JsValue`
enum and `Vec` arenas, and uses explicit `fails` values instead of panics. The
full module map is in
[`../crates/ae-js-vm/PORT_STATUS.md`](../crates/ae-js-vm/PORT_STATUS.md).

### Implemented (arena interpreter and extensions)

- **Arena values and symbols:** real Symbol primitives, descriptions,
  `Symbol.for`/`Symbol.keyFor`, well-known symbols (`iterator`, `asyncIterator`,
  `toStringTag`, `toPrimitive`, `species`, `hasInstance`, `isConcatSpreadable`,
  `match`, `matchAll`, `replace`, `search`, `split`, `disposables`),
  symbol-keyed properties via encoded internal keys,
  `Object.getOwnPropertySymbols`, symbol-skipping keys/JSON, boxed Symbol
  unwrapping, implicit Symbol-to-string TypeError.
- **Objects, functions, scopes, closures, classes:** class fields, private
  names/methods and brand checks, `super()`/`super.prop`, computed static keys,
  `RunInitializers`, local `var` bindings that do not leak to global, exception
  unwinding, BigInt equality.
- **Builtins and collections:** `Map`/`Set`/`WeakMap`/`WeakSet` with live
  iterators, `getOrInsert`/`getOrInsertComputed`, live `forEach`; array/string
  iterators and `Array.from`; `ArrayBuffer`, `SharedArrayBuffer`, 11 typed
  arrays, `DataView`, basic `Atomics`, endianness, BigInt elements,
  resize/transfer, `Uint8Clamped` rounding, sort/map/filter/reduce/find/copy/
  iterators.
- **Strings and RegExp:** `TextEncoder`/`TextDecoder` over `ae-encoding` with
  labels, BOM, fatal errors, streaming replay, and `encodeInto`;
  `exec`/`test`/`match`/`matchAll`/`search`/`replace`/`split`, named groups,
  duplicate-name collapsing, `/d` indices, replacement patterns/callbacks,
  global/sticky `lastIndex`, escaped source, RegExp constructor from RegExp-like
  objects, and prototype `[Symbol.match/matchAll/replace/search/split]` methods
  with `String.prototype` dispatch through those symbols.
- **Promises, generators, and async:** Promise constructor/resolve/reject/then/
  catch/finally/all/race/allSettled/any with thenable adoption, resolver/
  finally callbacks, pending-input combinators, microtask drain (uncaught
  microtask/job exceptions are reported without stopping later queued
  microtasks); Promise `@@species` getter, species-derived
  `.then`/`.catch`/`.finally`, static combinators using the receiver
  constructor prototype, constructor-prototype derived promises, and
  `class extends Promise` subclass prototypes; sync/async generators
  (`GeneratorStart`, `Yield`, `next`/`return`/`throw`, iterator/asyncIterator
  protocols), async functions with `Await` suspension/continuations, async
  generators, async-from-sync iterators, and `for await`
  `GetAsyncIterator`/`Await` stepping. Async-iterator `IterClose` awaits the
  promise returned by an async iterator's `return()` before unwinding
  (including rejection/abrupt-completion paths); async-generator `yield*`
  acquires async iterators, awaits delegated next/return/throw results and
  yielded values, forwards return/throw, and catches delegated rejection;
  `unwind_to`/`finally` records route abrupt completions through pending
  finally handlers.
- **Proxy and Reflect:** `Proxy` traps for get/set/has/deleteProperty/ownKeys/
  getOwnPropertyDescriptor/defineProperty/getPrototypeOf/setPrototypeOf/
  isExtensible/preventExtensions/apply/construct, forwarding,
  `Proxy.revocable`/revoker binding, and the `Reflect` namespace; core property
  operations route through traps and callable/constructable proxies participate
  in call/construct. Fundamental invariants are enforced for non-configurable
  data/accessor properties, target extensibility, ownKeys completeness,
  descriptor compatibility, prototype invariants, and trap-returned
  extensibility agreement. T96 adds proxy-of-proxy forwarding and revoked-proxy
  `TypeError` paths for get/has/keys/descriptors/define/setPrototypeOf/
  preventExtensions/spread/for-in/JSON.
- **Modules:** module graph prepare/compile/link/evaluate with per-module
  environments and `import.meta` (including `import.meta.resolve`), live import
  binding cells, namespace objects (sorted keys, null prototype, live
  accessors), top-level await and dependency ordering, cycle TDZ, JSON/text/
  bytes module defaults, dynamic `import()` graph extension through loaders/
  module data maps (`set_module_byte_data`/text/json/source, `clear_module_data`,
  `prepare_graph_with_data`), `with { type }` attributes, `import defer * as ns`
  and dynamic `import.defer()` lazy `[object Deferred Module]` namespaces
  (evaluate on get/has/descriptor access, re-export chains, shared evaluation
  errors), and source-phase imports/`import.source` for `<module source>` plus
  JSON/text/bytes module records returning cached `%AbstractModuleSource%`
  objects (host `$262.AbstractModuleSource` preferred, internal
  `[object ModuleSource]` fallback); ordinary source-text modules still reject
  source-phase imports.
- **WebAssembly JS API:** `WebAssembly.validate/compile/instantiate`, `Module`
  exports/imports/customSections, persistent live `Instance` values with
  start-once/unexported state, exported functions with JS↔Wasm conversions,
  imported JavaScript function callbacks bridged through resumable host-call
  steps (argument/result conversion, JS exception propagation, reentrant wasm
  calls), `Memory` buffer/grow, `Table`, `Global`, `Tag` (`type()` and tag
  imports/exports with declared-type validation and stable linked identities for
  imported and module-defined exported tags), imported memory/table/global/
  function/tag linking, `WebAssembly.Exception` (`new`/`is`/`getArg`/`stack`)
  plus uncaught wasm exception materialization with payload conversion,
  non-null `externref` globals/values and externref import/export through a
  per-realm intern table, externref `Table` JS `get`/`set`/`grow`/default values
  with canonical per-table slots synchronized into live instances including
  exported-only externref table writes, `CompileError`/`LinkError`/
  `RuntimeError`, and promise APIs over `ae-wasm`. T134 adds module start
  functions that call imported JavaScript through a hidden resumable start
  export (suspending/resuming via `Instance.invoke_step`), and multi-value
  host-callback results via `CreateListFromArrayLike` with exact result arity.
- **WebCrypto:** brand-checked `crypto`/`crypto.subtle` over
  `ae.storage.crypto`: SHA-1/256/384/512 digest, HMAC, AES-GCM/CBC/CTR/KW,
  HKDF/PBKDF2, ECDSA P-256/P-384/P-521, ECDH, RSA-OAEP/PSS/PKCS1_v1_5,
  Ed25519, X25519, `raw`/`jwk`/`spki`/`pkcs8` import/export, `generateKey`,
  `sign`/`verify`, `encrypt`/`decrypt`, `deriveBits`/`deriveKey`,
  `wrapKey`/`unwrapKey` (AES-KW, AES-GCM, AES-CBC, AES-CTR, RSA-OAEP),
  `getRandomValues`, and `randomUUID`; JWK metadata validation
  (`kty`/`alg`/`use`/`key_ops`/`ext`), cross-algorithm mismatch rejection, and
  JWK `alg`/`ext`/`key_ops` export metadata for secret and public/private
  RSA/EC/OKP keys are implemented.
- **Intl and Temporal:** `Intl.getCanonicalLocales`, `Intl.Locale`,
  `Intl.PluralRules`, `Collator`, `DateTimeFormat`, `NumberFormat`,
  `ListFormat`, `RelativeTimeFormat`, `DisplayNames`, `DurationFormat`, and
  `Segmenter` over CLDR 49 tables; `Temporal` `Duration`, `Instant`,
  `PlainDate`/`PlainTime`/`PlainDateTime`/`PlainYearMonth`/`PlainMonthDay`,
  `ZonedDateTime`, `TimeZone`, and `Now`. `Intl.Collator.prototype.compare`,
  `Intl.NumberFormat.prototype.format`, and `Intl.DateTimeFormat.prototype.format`
  are accessor getters returning cached per-instance bound functions (with
  legacy prototype-receiver compatibility for ported tests). T96 adds
  DateTimeFormat named-zone rules for common IANA zones with DST abbreviations/
  offset/generic names, `DurationFormat` per-unit display options +
  `formatToParts` + resolved unit options, `RelativeTimeFormat.formatToParts`
  decimal splitting, extended `Segmenter` grapheme/word rules, and Temporal
  `since`/`until` rounding options and named-zone offsets.
- **Browser-adjacent helpers:** `structuredClone` (Date, RegExp, boxed
  primitives, Error, Map/Set, ArrayBuffer/typed arrays/DataView cloning,
  ArrayBuffer transfer), `URL`/`URLSearchParams` over `ae.url`,
  `Event`/`DOMException`, `AbortController`/`AbortSignal` (`abort`/`any`/
  `timeout`, listener options, `onabort`), in-memory `localStorage`/
  `sessionStorage` and `Storage`, console record capture (drainable through
  `Realm.take_console_records`), timers (`run_due_timers`,
  `next_timer_deadline`), `performance.now`/`timeOrigin`, `queueMicrotask`,
  `requestAnimationFrame`/`cancelAnimationFrame`, `Array[Symbol.species]` and
  array copy-with methods, `WeakRef`/`FinalizationRegistry` (with explicit
  mark/sweep clearing unreachable WeakRef targets and invoking cleanup
  callbacks), `Blob`/`File` and Blob URLs (`URL.createObjectURL`/
  `revokeObjectURL`), `FormData`, `requestSubmit`/`formdata` events, and
  `ShadowRealm` (persistent inner global, separate per-realm intrinsic set
  and realm switching, wrapped-callable boundary, `importValue` over host
  loader or module source data map with T134 source-phase and non-source
  dependency resolution). T134 also implements a real `Function` constructor
  that parses/compiles dynamic bodies; `import.meta` in `Function` bodies
  throws `SyntaxError` per the Script goal.
- **Worker and WebSocket interfaces (T145):** real `Worker`/`WebSocket`
  EventTarget subclasses with `MessageEvent`/`CloseEvent`/`ErrorEvent`.
  Workers run classic scripts in isolated in-process arena realms through
  `Realm.set_worker_script_loader`/`Realm.set_worker_handler`, with
  structured-clone message delivery, async errors/terminate, and Blob URL
  resolution. WebSockets implement the CONNECTING/OPEN/CLOSING/CLOSED state
  machine, constants, events, and a stateless host transport
  (`Realm.set_websocket_handler` plus inbound `Realm.websocket_*` injection).
  Weak-GC root tracing covers transport payloads, WebSocket/Blob URL
  registries, and wasm externref intern seeds.
- **Streams, fetch objects, and Web Animations basics:** pure-arena
  `ReadableStream`/`WritableStream`/`TransformStream`, default controllers/
  readers/writers, queuing strategies (`highWaterMark`/`size`), enqueue/close/
  error, reader read/cancel/releaseLock/closed, writer write/close/abort/
  releaseLock/ready/closed/desiredSize, promise serialization, `pipeTo`/
  `pipeThrough`/`tee`, `values`/async iteration, transform start/transform/
  flush wiring, byte streams (`type: "bytes"`, `ReadableByteStreamController`,
  `ReadableStreamBYOBReader`, `ReadableStreamBYOBRequest` view/respond/
  respondWithNewView, BYOB partial reads), and writable `size`-based
  backpressure (`ready`/`desiredSize`); `Headers` (case-insensitive, sorted
  combined iteration, validation, forEach/entries/keys/values/size), `Request`,
  `Response` (status/statusText/ok/type/url/headers/body/clone/body mixin,
  static `json`/`error`/`redirect`), Blob/File body integration with lazy
  `ReadableStream` bodies, and `fetch()` over `HostFetchRequest`/
  `HostFetchResponse` via
  `Realm.set_fetch_handler(fn(HostFetchRequest) -> Result<HostFetchResponse, str>)`;
  `DocumentTimeline`/`AnimationTimeline`, `KeyframeEffect` timing/keyframe APIs,
  `Animation` playback/timing/ready/finished/events, `Element.animate`/
  `Element.getAnimations({ subtree })` with inline-style interpolation sampling,
  `EventTarget` (`addEventListener`/`removeEventListener`/`dispatchEvent`,
  once/object handleEvent), and `window`/`self`/`frames` global aliases with
  `EventTarget` methods on `globalThis`.
- **Arena DOM platform (T87):** installed by `Interp.install_dom_platform`
  into the arena state with snapshot sync hooks: `Node`/`Document`/`Element`/
  `Text`/`Comment`/`DocumentFragment`/`DocumentType`/`Attr`/`ShadowRoot`
  wrappers, selectors, `innerHTML`/`outerHTML`, `DOMParser`/`XMLSerializer`,
  `classList`, DOM event dispatch (capture/bubble, once/capture/signal/object
  handleEvent, stop/preventDefault, trusted host mouse/window events),
  `MutationObserver` microtask delivery, form controls/validation/reset plus
  T134 `FormData`/`requestSubmit`/`formdata` events and ARIA string/element
  reference reflection on `Element`/`ElementInternals`,
  `CSSStyleDeclaration`/`StyleSheetList`/`CSSStyleSheet`/`CSSRule` inline/
  stylesheet objects, `Range`/`Selection`, canvas 2D pixels and
  `CanvasRenderingContext2D`, FileReader shell, customElements registry with
  scripted `new` construction, definition upgrades, `observedAttributes` and
  connected/disconnected/attributeChanged callbacks, customized built-in
  elements (`extends`, parser `is`, upgrades), form-associated custom element
  basics with `ElementInternals`, shadow roots, named window
  properties, `NodeFilter`/`TreeWalker`/`NodeIterator`, `DOMRect`/
  `DOMRectReadOnly` constructors/`fromRect`/accessors/`toJSON` and branded
  `getBoundingClientRect()`, and `Element.animate`/`getAnimations` style
  sampling.
- **Pure DOM helper modules and JIT metadata:** host data types,
  `resolve_module_specifier`, 200-method `DomHost` trait with default bodies,
  DOM event/options/target-key helpers, traversal filter, namespace/equality
  helpers, parser dispatch, range/text helpers, CSS style declaration helpers,
  custom-element name grammar, `HTML_INTERFACES`, `MutationObserverInit`
  conversion, window-event brand checks, property cache, and JIT metadata
  types.
- **Layout-query handler protocol (T134):** `LayoutQuery`/`LayoutQueryResponse`
  and `Realm.set_layout_handler(fn(LayoutQuery) -> Result<LayoutQueryResponse,
  str>)` answer script-time `getBoundingClientRect`/`getClientRects`/`offset*`/
  `client*`/`scroll*`, `elementFromPoint`/`elementsFromPoint`, viewport size,
  `getComputedStyle` declarations, `FontFaceSet.check`, and `document.fonts`
  ready gating from a host-supplied synchronous snapshot. `ae-runtime`
  installs `ae.runtime.layout_host_query` with per-evaluation host layout
  snapshots; without a handler, rect/offset reads keep host-bound geometry
  samples and other layout reads return empty values.

### Missing or simplified (documented gaps)

These are calls that fail or surfaces that are absent rather than fake stubs:

- **Async/microtask edges:** async iteration disposal now awaits the promise
  returned by `return()`; direct TLA rejection and generator returns are
  exercised; `queueMicrotask` continuation ordering is FIFO as implemented.
- **Module edge cases:** source-phase imports/`import.source` support
  `<module source>` plus JSON/text/bytes module records via the module data
  maps; ordinary source-text modules reject source-phase imports. Module data
  maps/`prepare_graph_with_data` are exposed on `Realm`, and T97 wired
  `ae-testing`'s test262 executor to preload bytes/text/JSON module data through
  them. `eval('import.meta')` remains a parser SyntaxError.
- **Proxy invariant checking:** invariants are enforced for the common traps;
  proxy-of-proxy forwarding and revoked-proxy `TypeError` paths are covered for
  common operations, while some exotic target descriptor corner cases remain
  simplified.
- **WebAssembly:** imported JavaScript functions are bridged through resumable
  `ae.wasm` host-call suspension (`HostFunc.suspend` + `Instance.invoke_step`/
  `resume_step`/`cancel_step`) so arguments/results convert per the declared
  import signature, JS throws propagate as JS exceptions, and reentrant calls
  into wasm work; instances are persistent live `ae.wasm.Instance` values held
  on `Interp`, so start runs once and unexported globals/state persist.
  T134 makes module start functions that call imported JavaScript suspend
  through a hidden resumable start export, and multi-value host-callback
  results use `CreateListFromArrayLike` with exact arity. Externrefs are
  interned by value identity in a per-realm table; T145 adds weak-GC root
  tracing for externref intern seeds and transport registries, but there is
  still no arena sweeping of unreachable externrefs.
- **WebCrypto:** default per-realm CSPRNG is deterministically seeded from realm
  state because `std.sys.Random` capabilities cannot be propagated through
  `call_crypto_native`; embedders/tests can seed with
  `Interp.seed_crypto_random()`. `wrapKey`/`unwrapKey` support AES-KW plus
  AES-GCM/AES-CBC/AES-CTR/RSA-OAEP; RSA key sizes/exponents follow storage
  limits; JWK import validates `kty`/`alg`/`use`/`key_ops`/`ext`, RSA canonical
  exponents and multi-prime forms, rejects RSA/EC cross-algorithm mismatches,
  and emits `alg`/`ext`/`key_ops` export metadata for secret and public/private
  RSA/EC/OKP keys. The deterministic signers/primitives remain unaudited.
- **Intl/Temporal:** deterministic English/Western subset rather than full CLDR
  catalogs; collation accent folding is Latin-only; `DateTimeFormat` named zones
  use a deterministic rule table covering common IANA zones and fall back to UTC
  for other identifiers (no host TZif database loaded); number/currency/unit
  names are common subsets; `DisplayNames` short/dialect names simplified;
  `DurationFormat` covers common per-unit styles and `formatToParts` but not
  every locale pattern; `RelativeTimeFormat.formatToParts` splits decimal
  values; `Segmenter` supports extended grapheme and word rules but lacks full
  UAX #29/#14 dictionary segmentation (CJK/Thai/Lao/Khmer, abbreviations, emoji
  modifier completeness); bound accessor getters keep legacy prototype-
  property leniency for existing tests; Temporal's named-zone DST gap/overlap
  disambiguation and calendar arithmetic remain simplified.
- **Storage host:** `Realm.install_web_storage` installs in-memory arena-backed
  `localStorage`/`sessionStorage`; the generic `WebStorageHost` callback table
  is not retained (no trait objects), so embedder persistence, quota,
  transactions, and storage events are not delivered. Host persistence must go
  through `ae-storage` directly.
- **Console host:** records are captured on the realm and drained via
  `Realm.take_console_records`; `ConsoleHost` trait-object delivery is not
  possible, and `console.dir`/`table`/`group`/preview cycle formatting are
  partial.
- **WeakRef/FinalizationRegistry:** `Realm.collect_minor`/`collect_major` run an
  explicit mark/sweep weak-reference pass that clears unreachable WeakRef
  targets and invokes FinalizationRegistry cleanup callbacks, but arena object
  cells are not reclaimed and collection is not automatic on allocation
  pressure.
- **Streams/DOM/platform:**
  - Streams are pure-arena with byte/BYOB support and writable backpressure;
    some exotic byte-stream/tee/pipe/autoAllocateChunkSize edge cases remain
    simplified.
  - `fetch()` uses a function-pointer handler API (`Realm.set_fetch_handler`/
    `WindowProxy.set_fetch_handler_fn`) because Blood 0.0.26 has no trait
    objects, so `FetchHost` is not stored directly and the host must supply a
    stateless loader.
  - The arena DOM wrappers cover the tree, selectors, events, observers, forms,
    canvas 2D, CSSOM inline/sheet objects, ranges, selection, DOMParser/
    XMLSerializer, FileReader shell, shadow roots, named window access,
    TreeWalker/NodeIterator/NodeFilter, DOMRect, custom-element construction/
    upgrade/lifecycle, and `Element.animate`/`getAnimations` style sampling.
    Remaining gaps: without a layout handler, layout-backed reads keep
    host-bound geometry samples or empty values; a same-evaluation mutation
    followed by a layout read observes the pre-evaluation host snapshot (no
    re-entrant host callback); `Element.animate`/`listStyleImage` animated
    computed styles keep the VM fallback rather than using the layout handler;
    `document.fonts.check` is a family/generic availability check without
    glyph-coverage shaping; pseudo-element CSSOM covers only `::before`/
    `::after`; Workers are single-threaded cooperative in-process realms (no
    module worker scripts, `importScripts`, or `WorkerLocation`); WebSocket
    transport is host-driven with no bundled TCP client; full form submission
    encodings, `formStateRestoreCallback` settlement, scoped registries, and
    full custom-element reaction timing remain partial; `fetch()` remains a
    stateless function-pointer handler; stateful `DomHost`/`ConsoleHost`/
    `WebStorageHost` trait delivery (snapshot sync is used instead). `Blob`/
    `File` and Blob URLs are implemented standalone. A DOM host trait-object
    bridge is not feasible without a larger API redesign.
- **Array edges:** `ArraySpeciesCreate` is applied by `map`/`filter`/`slice`/
  `splice`/`concat`/`flat`/`flatMap`; `toSpliced`/`toSorted`/`copyWithin`/
  `toReversed`/`with` exist with generic array-like handling; extended-length
  and exotic descriptor corner cases remain simplified.
- **JIT/GC:** tiering hooks remain metadata-only; `Realm.collect_*` sweep weak
  references but do not reclaim arena cells, and the Rust crate's moving-GC/
  safepoint/deopt tests are not ported.
- **ShadowRealm:** each realm now bootstraps a separate intrinsic prototype and
  constructor set (with shared well-known/registered symbols) and switches it on
  evaluate and wrapped calls; module `importValue` supports source modules over
  the host loader or module source data map plus JSON/text/bytes module data
  maps (default export only, with ShadowRealm boundary wrapping); T134 resolves
  source-phase and non-source dependencies through module data maps/loaders;
  host `$262` source-phase hooks remain outside `importValue`.
- **Strings:** strings are UTF-8 `str`; lone UTF-16 surrogates render as U+FFFD
  outside sentinel-storage tests.

### Downstream effects

The arena VM's remaining boundaries (no re-entrant host layout callback inside
one evaluation, no stored host trait objects) explain the current adaptations
in `ae-runtime`, `ae-embed`, `ae-devtools`, `ae-shell`, `ae-shell-headless`, and
`ae-testing`. T87's `ae.runtime.dom_sync` bridge closed the largest DOM-global
gap:

- The live `RuntimeDomHost` document is imported into the realm's arena DOM
  before evaluation/document scripts/timers/host events and mutations are
  exported back afterward. Scripts that create/append elements, attach shadow
  roots, mutate attributes/style/classes, draw canvas pixels, register
  listeners, use `document.currentScript`, or run `window.onload` work
  end-to-end in `Embed`, the shells, and the WPT DOM harness.
- Trusted `DOMContentLoaded`/window `load` events fire, named-window
  publication runs, and trusted mouse events (`clientX`/`clientY`/button) reach
  realm listeners with `preventDefault` honored.
- T134/T144 wire `ae.runtime.layout_host_query` through
  `Realm.set_layout_handler`, rebuilding one host layout snapshot before
  evaluations that mention geometry, hit testing, CSSOM, viewport, or font
  APIs. Static scripted rect/client/offset/client/scroll reads,
  `elementFromPoint`/`elementsFromPoint` (closed-shadow retargeting),
  `getComputedStyle`, viewport, `document.fonts.check`, and `document.fonts.ready`
  work end-to-end. A mutation made and read inside the *same* evaluation still
  observes the pre-evaluation snapshot, and host-side tests retain the adapted
  `cssom_view`/fieldset cases through `RuntimeDomHost`/`Embed.with_document_mut`/
  `Embed.document`.
- `ae-devtools.Session.install_dom` installs the arena DOM platform;
  `Session.evaluate`/`run_script` still guard bare unbound identifiers because
  the arena tier resolves missing properties as `undefined` for compound reads.
- `ae-devtools.Session.fire_mouse_event` and `Embed.fire_mouse_event` now
  dispatch trusted mouse events into realm listeners; the older "explicit host
  error" behavior is gone.
- `ae-shell` `InteractiveBrowser.click_at` propagates real dispatch results into
  focus, checkbox/radio toggling, link navigation, and form submission; timer/
  rAF DOM mutations (for example `textContent`) synchronize back to the host.
  T143 adds seeded interactive HTTPS GET/POST navigation and script loading.
  Remaining limits are same-evaluation layout-backed script geometry, fetch
  host transport, and full animation timeline/cascade and custom-element
  upgrade reactions.
- `ae-shell-headless` runs scripts against the live document (T87 unblocked 10
  tests; T97 ported script `fetch()` through `OpenedLoader`/`NetLoader`,
  dynamic external classic script loading, nested static `iframe`/`object`
  child viewport rasterization, Selection/network/WPT fixtures, top-sites and
  daily-driver tests, closed shadow-root paint with host-side
  `elementFromPoint`, serve-stdin/binary CLI cases, and byte-exact goldens;
  T125 ported the six remaining `render.rs` cases, the live
  `https://example.com/` render case, CSS transition/`transitionend` dispatch
  into the realm, linear DOM reconciliation, and OS-TLS entropy seeding for
  document fetch; T129 closed stable `document.fonts` settlement with host
  font injection and layout metric binding, animation keyframe/easing and
  `listStyleImage` cascade sampling, and bounded worker-thread prefetch with
  `std.sys.Threads` propagation; T137/T144 ported seeded HTTPS subresources/
  prefetch/script/document fetches, nested frame `contentWindow`/
  `contentDocument` mutation plus parent `onload` bridging, `@color-profile`
  ICC prefetch/parse/application, the synchronous layout-query handler with
  host layout snapshots, and the un-adapted static scripted hit-test/fieldset/
  CSSOM-view/closed-shadow/generated-text cases) and pumps trusted load events.
  Its `serve` still uses `WindowProxy.eval` instead of the Rust CDP `Embed`
  session; remaining script gaps are same-evaluation mutation-then-layout reads,
  `Element.animate`/`listStyleImage` VM fallback, FontCheck without
  glyph-coverage shaping, pseudo-element CSSOM only `::before`/`::after`,
  nested-frame `contentWindow` exposing only `{document}` (no full child Window
  realm or cross-origin isolation), XHTML non-streaming, the skipped
  golden-regenerate helper, and transport-agnostic embedding.
- `ae-testing` runners execute real scripts and publish honest
  `ERROR`/`UNSUPPORTED` rows for missing surfaces. Curated WPT DOM fixtures
  report 20 PASS / 3 deliberate FAIL / 0 UNSUPPORTED (the three FAIL rows are
  deliberate failure-reporting fixtures in `reported-failures.html`); corpus
  `fetch()` remains host-lexical because the stateful `FetchHost` cannot
  capture `std.sys.Fs`. Its WPT DOM prelude still evaluates a `var`→`let` copy
  as a workaround for arena function-local `var` behavior. T97 wired the
  test262 module data-map APIs (bytes/text/JSON module preload through the host
  loader) and cooperative agent-execution/Atomics fallbacks.

## JavaScript pipeline beyond the VM

- **`ae-js-syntax`, `ae-js-bytecode`:** complete parsers and bytecode compiler;
  no known port-specific gap beyond the VM semantics below.
- **`ae-jit` (235 tests):** all planners and lowering ports are present
  (region, inline, loop OSR, safepoint, Tier 3, cache tests,
  deopt/integer/f64/multi-region/peak return tests). However, Blood `ae-js-vm`
  exposes no region-entry, OSR, forced-deopt, or telemetry hooks:
  - `run`, `run_function`, `eval_in`, `eval_in_report`,
    `eval_tier1_programs_report`, and tier-2/tier-3 wrappers evaluate through
    `Realm.eval` (the exact Tier 0 oracle) and return empty runtime telemetry
    (`entries = 0`, `completed = 0`, empty bailouts/regions/property caches,
    `max_frames = 0`). Plans and typed refusals are still reported honestly.
  - Loop OSR compilers are public and tested by driving compiled leaves
    directly; the interpreter does not invoke them at runtime.
  - GC safepoints are real over `ae-gc`, with explicit `Root.release`.
  - Tests that would assert Rust-specific JS outcomes compare against actual
    Tier 0 `Realm.eval` behavior where the arena VM differs (for example logical
    right shift on negative values in tested paths, `var`/loop completion
    differences, array holes/mapped `arguments`, `$262` helpers).
  - `tier3::run` is exposed as `tier3_run` to avoid a flat-namespace collision;
    plan/telemetry types live in `jit_types.blood`; randomization uses explicit
    `needs { std.sys.Random }`.
- **`ae-codegen`:** IR, equality saturation, ISLE lowering, arm64 and x86-64
  encoders, register allocation, constant blinding, and Spectre masking are
  ported. `emulate` runs the safe byte interpreter. `PublishedLeaves` performs
  strict W^X batch validation (empty, misaligned, foreign ISA, inconsistent
  arity) and then executes each leaf through the safe emulator for its ISA; no
  native executable page is mapped or called. `wx_execute` returns
  `JitUnavailable` for foreign ISA or unsupported host.
- **`ae-wasm` (171 tests):** numeric interpreter covers WebAssembly 3.0 types,
  validation, execution, integer/float operations, fixed-width SIMD, reference
  types, exceptions, stack switching, memory64, threads atomics, and Wasm GC
  struct/i31 storage. T124 adds resumable host-call suspension (`HostStep`,
  `HostFunc.suspend`, `invoke_step`/`resume_step`/`cancel_step`) and persistent
  live instance support for the JS WebAssembly bridge. Limits:
  - Wasm GC opcodes are not executed; structs/i31 are allocated for host/tests
    and arrays are decoded but rejected.
  - JIT leaves and loop OSR reuse `ae-codegen` safe emulation. Native execution
    is recorded separately from emulation/interpretation.
  - `Instance` has no `std.sys.Random` service, so compiled leaves use a
    deterministic fallback blinding key instead of OS entropy.
  - Shared-memory wait/notify is decoded and modeled in the shared store; a
    single-agent view has no other agent to notify. `ae-testing`'s WAT runner
    reports `Unsupported` for cross-agent shared-memory thread spawning.
- **`ae-jit-masm`:** same scope as the Rust crate — an arm64 threaded-interpreter
  dispatch skeleton assembler. No x86-64 backend; bytes are never mapped or
  executed.

## Networking (`ae-net`)

The HTTP/transport stack is clean-room Blood (**366 tests**; see
[`../crates/ae-net/PORT_STATUS.md`](../crates/ae-net/PORT_STATUS.md)):

- **HTTP/1.1:** message model, incremental parser, chunked coding, header/body
  limits, partitioned pooling, TLS resumption-ticket harvesting, and 0-RTT
  early request retry fallback; HTTP proxy (`ProxySettings`, absolute-form
  requests, CONNECT tunnels, Basic auth, bypass rules including IPv4 and T135
  IPv6 CIDR/port wildcards, pool isolation, per-hop redirects), SOCKS5
  (`socks5://`/`socks5h://`, no-auth/userpass, CONNECT host/IP, HTTPS tunnel),
  HTTPS proxy URLs (TLS to proxy, CONNECT, nested TLS 1.3 target handshake,
  T135 dedicated proxy TLS trust config), and T135 DoT resolver proxy over
  HTTP/HTTPS/SOCKS5 CONNECT including connection reuse.
- **HTTP/2:** clean-room frame codec, HPACK integration, flow control, RFC 9218
  priority, RFC 8441 Extended CONNECT; synchronous embedder-driven state machine.
- **HTTP/3:** QUIC varints, HTTP/3 frame codec, QPACK static-table codec plus
  the dynamic QPACK table/encoder/decoder instruction streams in
  `qpack_dyn.blood`; `h3_protected.blood` wires RFC 9114 frames and streams
  over protected QUIC, and `h3_client.blood` adds persistent UDP client
  sessions for `HttpClient.with_http3(true)` with dynamic QPACK, push
  consumption, push-to-cache, and Alt-Svc upgrade/fallback.
- **DNS:** clean-room wire codec (A/AAAA queries, compression-pointer loop and
  depth limits, TCP fallback), EDNS(0) OPT helpers with automatic
  `ResolverOptions.edns`/`edns_do_bit` attachment, and encrypted resolver
  transports DoH (POST/GET/gzip-deflate/opt-in HTTP/2/opt-in HTTP/3 over
  protected QUIC, with PSK resumption and `doh_proxy` HTTP/SOCKS5/HTTPS proxy
  routing through `HttpClient`), DoT (reuse helper, PSK resumption, and T135
  `dot_proxy` over HTTP/HTTPS/SOCKS5 CONNECT), and DoQ (address failover), plus
  an opt-in bounded retry policy.
- **Client helpers:** cache, cookies, HSTS, HTTP/SOCKS5/HTTPS proxies,
  reputation, user agent, partitions, redirect modes, per-stage wall-clock
  `Timeouts`, H2 header filtering, loopback tests with scripted servers, WPT
  fetch rows, and HTTP/3 routing with `NegotiatedProtocol.Http3`,
  `HttpClient.h3_connections_opened`/`h3_goaway_events`/`h3_fallbacks`/QPACK
  metrics/push-cache counters.

### Transport capabilities now implemented

- **TLS 1.3 wire protocol:** `tls_messages.blood` implements standard RFC 8446
  handshake messages/extensions (including `quic_transport_parameters` 0x0039)
  and `tls_handshake.blood` drives ClientHello/ServerHello/HelloRetryRequest/
  EncryptedExtensions/Certificate/CertificateVerify/Finished; `tls.blood`
  provides record protection with `TLS_AES_128_GCM_SHA256`,
  `TLS_AES_256_GCM_SHA384`, and `TLS_CHACHA20_POLY1305_SHA256`, per-direction
  sequence numbers, KeyUpdate, alerts, and close_notify. Supported key shares
  are X25519/P-256/P-384; server CertificateVerify supports RSA-PSS, ECDSA
  P-256/P-384/P-521, and Ed25519, with client verification against leaf SPKI.
  Live cross-connection resumption is wired to real TCP connections:
  `ServerConnection` owns a `TlsTicketStore` (with `with_ticket_store` and
  ticket-store accessors), post-handshake NewSessionTicket messages are sealed
  under application traffic keys, and `ClientConnection` exposes
  `receive_session_tickets`/`take_session_tickets`/`take_ticket_store`,
  `psk_selected`, `early_data_offered/accepted`, and `early_traffic_secret`;
  loopback tests resume over PSK and cover accepted/rejected 0-RTT early data.
  Client-certificate signing covers Ed25519, RSA-PSS (seeded deterministic
  EMSA-PSS), and seeded deterministic ECDSA P-256/P-384/P-521 (RFC 6979-style
  HMAC-DRBG nonces, low-S normalization).
- **X.509 and trust:** DER/PEM parsing and validation, root stores
  (`RootCertStore`, `from_der`, `from_pem`), `TrustStoreProvider` and standard
  distribution PEM bundle paths, server/client chain verification, EKU and
  name-constraint enforcement (including intermediate SANs), P-521 support,
  client-certificate authentication, and DER CRL/OCSP parsing with revocation
  material integrated into verification. OCSP responder signatures are
  cryptographically verified (RSA-PKCS1/RSA-PSS/ECDSA/Ed25519, using embedded
  responder certificates authorized by the issuer when present) and OCSP
  status fails closed on invalid responder signatures. Certificate host
  matching normalizes IDNA/punycode via `ae.url.domain_to_ascii` and fails
  closed on invalid non-ASCII at UTF-8 boundaries; timestamps enforce exact
  civil calendar-day validity bounds; RSA-PSS parameters are inferred when
  omitted, `id-RSASSA-PSS` SPKI keys are supported, and PSS parameter
  restrictions are enforced. Client authentication includes
  `ServerConfig.with_client_auth_revocation_material`/
  `with_client_auth_revoked_serials` hooks and explicit refresh/clear helpers;
  `x509_fetch_crl`/`x509_fetch_ocsp` and refresh-plan helpers loopback-test
  live-shaped fetches; T114 adds `_with_config` variants accepting a caller
  `ClientConfig` (pinned verifier or explicit trust roots, HTTPS accept/reject
  loopback tested) and an OCSP request nonce extension encoding; T119 adds
  OCSP requestorName encoding plus response nonce echo/freshness verification,
  per-plan TLS configuration (`X509RevocationRefreshPlan.with_client_config`),
  and verified fetch/refresh helpers. Explicit
  zeroization helpers exist (`tls_zeroize_bytes`, `tls_zeroize_byte_vecs`,
  ticket-store zeroize). Opt-in macOS `KeychainFfi`/`KeychainProvider` helpers
  expose PEM bundle storage/loading with isolated-keychain live verification
  only.
- **QUIC:** protected packet layer (Initial/0-RTT/Handshake/1-RTT key
  derivation, AES and ChaCha20 AEAD, header protection, packet-number coding,
  Retry integrity, version negotiation, coalescing, frame codecs, CRYPTO
  reassembly, 1-RTT key phase), protected state machine (stream limits,
  RESET_STREAM/STOP_SENDING, stream priority scheduling, proactive MAX_STREAMS
  granting, path validation, 0-RTT packet emission/processing and rejection
  fallback, outgoing/incoming ECN with ACK_ECN and CE congestion response,
  server-endpoint PATH_CHALLENGE on changed source addresses with per-path
  anti-amplification, NEW_TOKEN, stateless reset, multi-CID dispatch, active-
  limit CID rotation, automatic key rotation, RFC 9002 NewReno congestion/
  persistent congestion with advisory pacing, frame-metadata retransmission
  ledger with priority/epoch ordering, PTO handling), automatic transport-
  parameter extension negotiation with negotiated flow-control/stream/CID/
  idle-timeout/migration limits, connection close/draining/idle-timeout states,
  and a loopback UDP transport adapter (`quic_udp.blood`).
- **HTTP/3 over protected QUIC:** `h3_protected.blood` sets up client control/
  QPACK streams, validates server SETTINGS, encodes/decodes requests/responses
  and DATA/FIN, and is tested end-to-end over a TLS 1.3-over-QUIC loopback
  handshake. `H3ControlTracker` parses SETTINGS/GOAWAY/MAX_PUSH_ID/CANCEL_PUSH;
  cancellation uses RESET_STREAM; server push writes PUSH_PROMISE and push
  streams and supports CANCELLED_PUSH; `H3StreamTable` enforces stream ID
  parity, half-close/reset state, GOAWAY decrease-only IDs, MAX_PUSH_ID
  increase-only limits, and push cancellation. `H3DynamicEndpoint` runs dynamic
  QPACK encoder/decoder streams with `SETTINGS_QPACK_BLOCKED_STREAMS`
  blocked-stream budgets, parked-section retry/backpressure, capacity-limit
  checks, deferred oversized inserts, and literal fallback. `h3_client.blood`
  backs `HttpClient.with_http3(true)` over real UDP sockets with persistent
  per-origin sessions, headers/POST/multiple requests, GOAWAY drain, automatic
  reconnect, dynamic QPACK, push consumption (`take_h3_pushes`/`poll_h3_pushes`),
  push-to-cache, and Alt-Svc auto-upgrade/fallback (`h3_fallbacks`).
- **T135 proxy TLS trust, IPv6 CIDR bypass, DoT proxy, and external loopback
  interop:** `ProxySettings.tls_config` and
  `HttpClient.with_proxy_tls_config` verify HTTPS proxy certificates
  independently of target trust (wrong-pin tests, pool identity distinguishes
  dedicated-trust proxies); `ProxySettings.should_bypass` matches IPv6 CIDR
  entries (`/0`–`/128`, bracketed hosts); `ResolverOptions.dot_proxy` routes
  DoT over HTTP/HTTPS/SOCKS5 CONNECT including connection reuse. Standalone
  probes outside the default suite recorded OpenSSL 3.6.3 loopback interop:
  Blood client ↔ `openssl s_server` TLS 1.3 with ALPN `http/1.1`,
  pinned-certificate TLS GET, wrong-pin rejection, and TLS 1.2 fail-closed
  (`TLS alert: protocol_version`); `openssl s_client` ↔ Blood
  `ServerConnection` `Verification: OK`, TLS 1.3, AES-128-GCM,
  `rsa_pss_rsae_sha256`, ALPN `http/1.1`, and HTTP 200.

### Remaining gaps (honest list)

- **Security status:** Blood's `std.crypto`, `ae.storage.crypto`, and the TLS/
  QUIC stack are early, **unaudited**, and not production-ready. External
  interop evidence is limited to loopback TLS 1.3/HTTP/1.1 probes against the
  local OpenSSL 3.6.3 CLI; QUIC, HTTP/3, and encrypted DNS remain untested
  against external stacks. Deterministic ECDSA P-256/P-384/P-521 and seeded
  RSA-PSS derivations are unaudited. Do not rely on them for production
  confidentiality or integrity.
- **TLS/X.509:**
  - No native platform keychain outside macOS; the opt-in macOS `KeychainFfi`
    bridge's isolated keychain path was live-verified in a standalone fixture
    copy, but the default login-keychain path, ACL/biometric policies, and
    Linux/Windows stores are unverified or stubbed (`Unavailable`). The
    workspace does not grant `allow_ffi` on `ae-net` edges, so in-tree tests
    cannot provide `KeychainFfi`; callers must add the grant/symbols/provide.
  - `ServerConfig` revocation is snapshot-based with explicit refresh helpers;
    `x509_fetch_crl`/`x509_fetch_ocsp` and plan helpers loopback-test
    live-shaped fetches; T114 `_with_config` variants support a caller pinned
    verifier or explicit trust roots over HTTPS (loopback accept/reject
    tested); T119 adds per-plan TLS config (`with_client_config`), OCSP
    `requestorName` encoding, and response nonce echo/freshness verification
    with verified fetch/refresh helpers. Remaining gaps: no arbitrary
    function-pointer callbacks (function types are not `Portable`), no
    in-handshake fetch or timed/background auto-refresh scheduler, and default
    fetch helpers still use structural TLS checks. Loopback revocation tests
    cover cleartext HTTP and pinned/root-trusted HTTPS.
  - HTTP client 0-RTT early data is limited to tickets whose ALPN is
    `http/1.1` and requests fitting `max_early_data_size`; HTTP/2 early request
    encoding is not attempted. Server rejection skip defaults remain 16 records
    / 64 KiB (configurable) rather than the full ticket-advertised allowance.
  - CRL/OCSP/PSS/ECDSA fixtures are generated locally; T135 adds loopback
    TLS 1.3/HTTP/1.1 interop probes against the local OpenSSL 3.6.3 CLI, but
    there are no external-network or BoringSSL/interoperability-suite tests.
  - Default `client_config` still performs only structural certificate checks,
    not trust-anchor authentication; use explicit roots/verifier/trust-provider
    configuration (or keychain adapters) when trust is required.
  - Key material in `Vec<u8>` is not automatically zeroized (Blood has no
    destructors); zeroization helpers are explicit.
- **QUIC:**
  - Still a compact protected state machine rather than full RFC 9000/9001/
    9002: frame packing/multiplexing remains simplified; congestion recovery is
    NewReno-style plus an advisory pacing helper (no enforced pacing scheduler
    or full RFC 9002 recovery). Transport parameters auto-exchange and
    negotiated limits are implemented; 0-RTT early data still uses the cached
    ticket suite and conservative defaults before peer parameters arrive.
  - Key-phase updates are supported and connection-tested; automatic rotation
    remains count-based (`with_key_phase_limit`) rather than time-based.
  - Connection close/draining and idle-timeout state transitions are modeled
    with 3*PTO draining bounds; closing before 1-RTT keys exist does not emit a
    long-header close frame.
  - No external interop tests against independent QUIC stacks.
- **HTTP/3:**
  - Alt-Svc auto-upgrade/fallback and dynamic QPACK are implemented on the
    `HttpClient` path; HTTP/3 still requires a client entropy seed and remains
    opt-in for forcing via `with_http3(true)` (automatic discovery via Alt-Svc
    is on by default unless `without_alt_svc()`).
  - Dynamic QPACK implements blocked-stream parking/retry and capacity
    backpressure for the integrated client path, but encoder dynamic insert
    acknowledgment heuristics remain compact (no full RFC 9204 blocked-stream
    drain scheduler or dynamic-table size tuning beyond SETTINGS/literal
    fallback).
  - Server push can be consumed via `take_h3_pushes`/`poll_h3_pushes`, decoded
    with dynamic QPACK, and cacheable pushes stored in the partitioned cache;
    promised `:path` extraction decodes static-QPACK PUSH_PROMISE blocks only,
    so dynamic-QPACK-encoded promises are consumed without a cache path. Push
    policy heuristics beyond MAX_PUSH_ID/CANCEL_PUSH and RFC 9111 storability
    are not implemented.
  - Legacy static H3 helpers remain in-tree as static-mode/codec compatibility
    building blocks; when a proxy is active ALPN `h3` is filtered out and
    HTTP/3/Alt-Svc paths are skipped, so there is no HTTP/3/QUIC-over-proxy
    (MASQUE/CONNECT-UDP) transport; no external HTTP/3 interop tests.
- **Proxy transport:**
  - Implemented: HTTP proxy (absolute-form HTTP, CONNECT for HTTPS, Basic auth,
    bypass rules including IPv4 and T135 IPv6 CIDR and port wildcards, pool
    isolation, per-hop redirects), SOCKS5 (no-auth/userpass, CONNECT host/IP,
    HTTPS tunnel, `socks5://`/`socks5h://`, DoH over SOCKS5), HTTPS proxy URLs
    (TLS-to-proxy CONNECT + nested TLS 1.3 target handshake, Basic auth, T135
    dedicated proxy TLS trust config), DoT through `ResolverOptions.dot_proxy`
    over HTTP/HTTPS/SOCKS5 CONNECT including reuse, and DoH through
    `ResolverOptions.doh_proxy` via `HttpClient`.
  - Remaining gaps: no PAC fetching or in-client `PacEvaluator` invocation
    (only `ProxySettings.from_pac_result` parsing of a host-provided result);
    proxy auth is Basic only for HTTP/HTTPS proxies and SOCKS5 supports
    no-auth/userpass only; no Digest/NTLM/Negotiate proxy auth; no proxy option
    for DoQ or plaintext resolver transports; no MASQUE/CONNECT-UDP or
    HTTP/3-over-proxy; HTTPS proxy forces ALPN `http/1.1` and has no proxy TLS
    session resumption/0-RTT; nested TLS target early data is not attempted.
    All proxy tests are loopback only.
- **DNS resolver transports:**
  - No system resolver integration: resolver selection is explicit by endpoint;
    the OS resolver (`std.sys.Dns.resolve`) is only used to resolve a non-IP,
    non-`localhost` resolver endpoint hostname. No system trust-store
    auto-integration; callers needing authentication must pass
    `resolve_with_config` with a pinned verifier/roots.
  - EDNS(0) OPT encode/parse helpers exist, and T119 adds automatic OPT
    attachment via `ResolverOptions.edns`/`edns_do_bit` (payload size 1232,
    optional DO bit) across resolver transports; per-resolution custom EDNS
    payload size/options are not exposed through `ResolverOptions`, and there
    is still no DNSSEC validation, TSIG, EDNS COOKIE/ECS policy, or DNS message
    ID randomization beyond the 16-bit query ID for DoH/DoT (DoQ uses ID 0 per
    RFC 9250).
  - DoH supports HTTP/1.1 POST/GET, an opt-in HTTP/2 path through the in-crate
    `HttpClient` pool, an opt-in HTTP/3 path over protected QUIC, PSK
    resumption (`ResolverOptions.doh_resume`), and HTTP/SOCKS5/HTTPS proxy
    routing through `ResolverOptions.doh_proxy` (falling back to TCP CONNECT
    with `h2`/`http/1.1` and bypassing the custom HTTP/1.1 `doh_resume` path).
    HTTP/1.1 paths still open a new TLS connection per query. Gzip/deflate body
    decoding has a dedicated loopback test. DoT connection reuse is available
    via `resolve_dot_reused`, T119 adds PSK resumption via
    `ResolverOptions.dot_resume`/`resolve_dot_resumed`, and T135 adds
    `ResolverOptions.dot_proxy` over HTTP/HTTPS/SOCKS5 CONNECT including reuse;
    default resolution still opens a new TLS connection per query, and
    DoQ/plaintext resolvers have no proxy option. DoQ fails over across endpoint addresses and reuses
    one QUIC connection across A/AAAA queries, but has no 0-RTT/resumption or
    retry tokens. The retry policy is opt-in (default `resolve_with` remains
    single-attempt), retries only the same transport/endpoint, and has no
    cross-transport fallback.
  - Caller timeouts bound connect, query exchange, and response reads, but the
    in-crate TLS handshake after TCP connect uses blocking record reads not
    individually bounded by the socket timeout; DoQ handshake polling is bounded
    by the shared deadline.
  - Only loopback tests exist against the in-crate stacks; no external DoH/DoT/
    DoQ interoperability tests. No external network tests were run.
- **Live network tests are loopback/scripted.** `ScriptedServer`,
  `tls_loopback_tests.blood`, `dns_loopback_tests.blood`,
  `revocation_fetch_tests.blood`, and `proxy_tests.blood` use real loopback
  TCP/UDP or in-memory fixtures but no external servers, real DNS, or
  live-internet conformance. T135 additionally ran standalone loopback probes
  against the local OpenSSL 3.6.3 CLI (TLS 1.3/HTTP/1.1 only); those probes are
  outside the committed suite and do not cover QUIC, HTTP/3, or DNS.
- `ae-net` declares `ae-specgen` as a dependency; its MIME-type tests use
  `ae.specgen.parse_json`. T111/T126 cleanup left `ae-net` at 12 advice-only
  lint findings.

## Graphics and shaders

- **`ae-gpu` (38 tests: 37 macOS + 1 Linux-only):** the safe HAL is complete (types, validation,
  resources, pipelines, command encoding, error variants, tests). The portable
  `Device` API validates every request and routes `BackendKind.Metal` on macOS
  arm64 to the real native Metal driver in `metal/native.blood`
  (`MetalDevice`) through the safe `MetalFfi` service backed by
  `metal_bridge.c` (1,724-line C shim; C mode on all targets, stubs off Apple),
  and routes `BackendKind.Vulkan` to the native Vulkan 1.3 driver through
  `VulkanFfi`/`vulkan_bridge.c` on every host. `Device.new`, `new_preferred`,
  shader compilation, pipeline/resource creation, transfers, compute dispatch,
  render-pass execution, and release carry `needs { MetalFfi, VulkanFfi }`;
  off macOS `BackendKind.Metal` returns `BackendUnavailable`, while portable
  `Device` Vulkan returns typed `BackendUnavailable` off Linux or when
  `libvulkan.so.1` is missing (no silent software fallback). `Metal` and
  `Device.new_preferred()` remain on the native Metal path unchanged. The live
  in-tree tests cover device lifecycle, compute/buffer roundtrip, triangle
  render/texture roundtrip, stage-in draw, typed error paths, WGSL differential
  semantics, and stage-in packing/validation. Direct `MetalDevice`/
  `MetalShaderLibrary`/`MetalComputePipeline`/`MetalRenderPipeline`/
  `MetalBuffer`/`MetalTexture` APIs expose MSL library compilation,
  compute/render pipelines (including Metal `vertexAttributes` stage-in
  reflection), shared buffers/textures, CPU read/write, compute dispatch,
  one-draw render pass, and explicit release with HAL validation and typed
  `GpuError` variants.
- **Native Vulkan 1.3 (T93/T118/T141):** `vulkan_bridge.c` (2,235 lines)
  under `VulkanFfi` and `VulkanDevice`/`VulkanShaderLibrary`/
  `VulkanComputePipeline`/`VulkanBuffer`/etc. loads `libvulkan.so.1` via
  `dlopen`/`dlsym`, creates a surfaceless instance/device/queue, SPIR-V shader
  module, compute pipeline/layout, host-visible buffer with
  map/flush/invalidate, compute dispatch with command/descriptor pools, and
  explicit reference-counted release. Graphics pipeline, texture, and
  render-pass entries preserve the Rust compile-time typed milestone errors
  (not faked), matching Rust's intentionally incomplete Vulkan backend. Off
  Linux, or on Linux without `libvulkan.so.1`, entry points return
  `BackendUnavailable`. T141 resolves SPIR-V interface emission for
  statically-used globals (including through helper-call closure), rejects
  missing interface variables and misplaced merge instructions, fixes
  `FragCoord`/matrix decorations/scalar `mix`, and contains the Vulkan loader
  probe. Live Linux verification now exists on lavapipe: the Linux-only
  in-tree test `ae.gpu.live linux vulkan portable device computes via wgsl
  spirv` passes on x86_64 Ubuntu 24.04 (returns `[7, 11, 17, 27]`), and
  cross-built Docker probes on native aarch64 created a live lavapipe device
  and compute pipeline (native compute returns 42; portable `Device.new(
  BackendKind.Vulkan)` + WGSL compile also succeeds). No physical GPU was
  exercised, non-coherent memory paths were not forced, many live Linux
  features remain unverified, and render/texture/render-pass remain typed
  milestone errors. T118 wired portable `Device` Vulkan to this native path on
  every host with no software fallback.
- **Capability propagation:** Blood 0.0.26 computes `.Ffi` capability from
  workspace-root reachability along `allow_ffi: true` edges. The workspace
  grants `allow_ffi: true` on `ae-gpu` in `ae-raster`, `ae-compositor`,
  `ae-webgpu`, and `ae-paint`; `ae-shell` grants `allow_ffi: true` on `ae-gpu`,
  `ae-raster`, `ae-compositor`, and `ae-paint` and provides
  `ae.gpu.MetalFfi` and `ae.gpu.VulkanFfi` alongside
  `AppKitFfi`/`KernelSandbox` at its `main`/test roots. Package tests provide
  both services as well. Every function transitively reaching the native
  drivers carries `needs { ae.gpu.MetalFfi, ae.gpu.VulkanFfi }` where both
  branches are possible.
- **Pure-Blood software core:** `software.blood` has no FFI and is retained
  only as a standalone helper execution core over `ae-shader` IR (SPIR-V
  validation, host-visible buffer state, software compute dispatch, and typed
  milestone errors for incomplete graphics/texture operations) and pure helper
  tests; portable `Device` no longer consults it.
- **`ae-shader`:** WGSL/GLSL parsers, validator, MSL 3.x and SPIR-V 1.5
  emitters; T141 emits all statically-used interface variables per entry point
  (including helper-call closure), rejects missing interface variables and
  misplaced merge instructions, fixes fragment `FragCoord`, uniform matrix
  block decoration, and scalar-weight `mix`; `spirv-val --target-env vulkan1.2`
  returns 0 for the WGSL compute/render and GLSL vertex/fragment samples. No
  GPU execution; execution runs through the `ae-gpu` portable `Device` (native
  Metal on macOS when `MetalFfi` is provided; native Vulkan via
  `VulkanDevice`/`VulkanFfi`; `software.blood` retained as a helper module
  only).
- **`ae-raster` (51 local tests):** CPU scanline/sample rasterizer plus
  `HybridRasterizer`, which builds WGSL shaders and submits through the
  preferred `ae-gpu` backend (native Metal on macOS with `MetalFfi`; Vulkan
  execution is Linux-only, with lavapipe compute verified in T141; GPU paint
  test gated per Rust cfg). T95 removed whole-pixel snapping
  and matches Rust analytic fractional-edge coverage (tests pin exact reference
  pixel values for fractional rectangles/clips/gradients/paths/glyphs and 0.8px
  text decoration rows); `ae-shell-headless` `inline.png`, `block.png`, and
  `flex-grid.png` are byte-exact. A scoped graph query reports 127 picked
  (including transitive `ae.paint`/`ae.shell`/`ae.testing` tests). `ae-raster`
  does not parse font bytes; glyph outlines are supplied by `ae-text`.
- **`ae-compositor`:** tile grid, transforms, clock, frame schedule, and
  `present_one_frame` over the `ae-gpu` Metal render path (7 tests; needs
  `MetalFfi`/`VulkanFfi` and returns typed errors when Metal is unavailable).
- **`ae-webgpu`:** validates compute WGSL and dispatches a single increment
  shader through the portable `ae-gpu` `Device(BackendKind.Metal)` when Metal is
  available, returning `ValidatedOnly` otherwise; it is not a W3C WebGPU
  implementation.

## Platform, FFI, and process isolation

- **`ae-appkit`:** live macOS window through a dedicated C/Objective-C shim
  (`appkit_bridge.c`, 486 lines) and the safe `AppKitFfi` service. Requires the
  main thread; CPU RGBA frames are uploaded as `CGImage` into a `CALayer`.
  `CAMetalLayer`/Metal textures, `IOSurface` zero-copy, and `CVDisplayLink`
  pacing are out of scope. Blood has no destructors: callers must use
  `Window.release`. The native window path is macOS-only (the main-thread
  AppKit window test is gated `@target(os: "macos")` in T142); `ae-shell` adds
  `Dep { name: "ae-appkit", allow_ffi: true }`.
- **`ae-sandbox` (16 tests):**
  - macOS applies a real strict Seatbelt profile via `sandbox_init`
    (`(version 1) (deny default) (allow sysctl-read)`), with `sandbox_free_error`
    for errors.
  - Linux default path enforces `prctl(PR_SET_NO_NEW_PRIVS)` only;
    seccomp-BPF and Landlock are **policy models** there. T103 adds opt-in
    kernel enforcement through `LinuxSandboxFfi` and `sandbox_bridge.c` (833
    lines): `apply_linux_seccomp` installs a seccomp-BPF deny-list over
    capability categories (audit arch x86_64/aarch64, x32 blocked, forbidden
    categories return `EPERM`, baseline allowed), `apply_linux_landlock` probes
    Landlock ABI and installs `.NoFilesystem` or `.PartitionReadWrite`
    `PATH_BENEATH` rules via raw syscalls, and `apply_linux_kernel_sandbox`
    runs Landlock then seccomp. Cross-compiled cleanly for Linux x86_64/aarch64
    and macOS stub links/tests pass. T138 live Linux probes on native aarch64
    Docker (LinuxKit 6.12.76) confirmed seccomp installation and `EPERM` on a
    following `socket(AF_INET, SOCK_STREAM, 0)`, and Landlock
    `.NoFilesystem`/`.PartitionReadWrite` apply; x86_64 seccomp was only
    exercised under Docker qemu emulation (`PR_SET_SECCOMP` returned `EINVAL`
    for the emulated probe). Seccomp is a deny-list (NetworkBroker does not
    filter socket domains/addresses by argument; DisplayBroker only restricts
    socket/socketpair to `AF_UNIX`); Landlock network/scoping rules (ABI 4+)
    are not installed; storage partition paths are caller-supplied; namespace
    isolation (`CLONE_NEW*`) remains a policy model. Opt-in callers need
    `allow_ffi: true`, the two Linux bridge symbols in their root's
    `Ffi.symbols`, and `provide { LinuxSandboxFfi }`.
  - Blood has no `pre_exec`: child-side inheritance of the IPC fd is reproduced
    by temporarily binding the child socket end to fd 3 in the parent around
    spawn and restoring any previous descriptor afterwards; this window is
    process-wide rather than isolated in the forked child.
  - FFI symbols are declared in `package.blood` (`sandbox_init`,
    `sandbox_free_error`, `prctl`, `strlen`, `memcpy`, `dup2`, `fcntl`,
    `close`; Linux opt-in symbols in `LinuxSandboxFfi`).
- **`ae-kernel`:** complete broker logic; `KernelSandbox` service has a `Live`
  layer (delegates to `ae.sandbox`) and an `InProcess` layer used by
  `IsolatedSession.in_process_ipc` tests so the kernel package does not need FFI
  capability in-process.
- **`ae-renderer`:** applies `SandboxProfile.Renderer` and runs the handshake
  loop. `verify_sandbox_blocks_forbidden_read` checks `/etc/hosts` denial on
  macOS only; elsewhere it returns true because only `PR_SET_NO_NEW_PRIVS` is
  applied on the default path.
- **`ae-embed-ffi` (14 tests):** exports `aux_engine_abi_version` and
  `aux_engine_eval`; every call validates pointers, UTF-8, and lengths and
  creates a fresh realm (no handle survives across calls). `out_len` uses
  `MutPtr<u64>` because Blood rejects `MutPtr<std.ffi.CSize>` in `@export`; on
  64-bit hosts the binary ABI matches `size_t *`, while the generated header
  spells `uint64_t *`. The Python cdylib smoke test is represented by direct
  exported-symbol tests; the extracted ABI was additionally probed with the
  Rust smoke script in a standalone probe package (see
  `crates/ae-embed-ffi/PORT_STATUS.md`).
- **`ae-gpu` native bridges:** `metal_bridge.c` plus `MetalFfi` and
  `vulkan_bridge.c` plus `VulkanFfi` are capabilities provided at program roots
  (`allow_ffi: true` + `provide { ae.gpu.MetalFfi, ae.gpu.VulkanFfi }`;
  workspace grants in `ae-raster`, `ae-compositor`, `ae-webgpu`, `ae-paint`,
  `ae-shell`). Off macOS, `MetalDevice.new`/`Device(BackendKind.Metal)` return
  `BackendUnavailable`; C stubs keep Linux links working. Portable
  `Device(BackendKind.Vulkan)` routes to native `VulkanDevice` on every host
  with typed `BackendUnavailable` off Linux/missing `libvulkan.so.1` and no
  software fallback; live lavapipe compute is verified on Linux x86_64/aarch64
  (no physical GPU, non-coherent paths untested, many features unverified).
  `software.blood` is retained as a helper module only.
- **`ae-net` Keychain:** opt-in macOS `KeychainFfi` over `keychain_bridge.c`
  (683 lines), exporting `keychain_*`, isolated-keychain helpers,
  `KeychainProvider`, and PEM-bundle adapters. Seven pure tests cover
  validation/status mapping/in-memory roundtrips; an isolated temporary-keychain
  live probe passed in a standalone fixture copy outside the repo. The default
  login-keychain path is unverified, ACL prompts and non-macOS backends are
  stubs/absent, and the workspace does not grant `allow_ffi` on `ae-net` edges.
- **`ae-text` CoreText:** opt-in macOS `CoreTextFfi` over `coretext_bridge.c`
  (365 lines) enumerates font descriptors through a scan callback; non-Apple
  builds are stubs. Committed tests cover the pure record codec; live FFI tests
  require caller capability/provide. Pure filesystem discovery remains the
  default.
- **`bindings` (19 tests):** models the C ABI contract and binding error/retry
  behavior through a `Native` service (`Native.CAbi` layer using `CSymbols`,
  plus deterministic test providers). It is not a compiled Swift/Kotlin/
  Python/TS binding package in Blood; `ae-embed-ffi` holds the actual exported
  C symbols.
- **`ae-ipc` / `ae-ipc-schema`:** complete framed Unix-socket channels and
  binary wire validation; file descriptors are linear and closed explicitly.
- **`ae-a11y`:** the macOS `NSAccessibility` adapter is a pure-Blood model
  (role/attribute/action data), with no AppKit link.

## Host runtime, shells, embedding, and testing

- **`ae-runtime` (239 tests):** full host-side DOM host (`RuntimeDomHost`
  implements every `DomHost` method), event loop, `WindowProxy`, Web Storage
  runtime, script preparation, document views/hit testing, layout-tree
  projection, replaced content, stylesheets/imports, SVG text/effects. T87 adds
  `dom_sync.blood` snapshot import/export (shadow-root/canvas/form/stylesheet
  sync), trusted `DOMContentLoaded`/`window load` dispatch, and
  `WindowProxy.set_fetch_handler_fn` stateless fetch pointer. T97 adds the
  stateful `script_fetch.blood` host queue (wired to the headless
  `OpenedLoader`/`NetLoader`), `pending_script_sources` for dynamic external
  classic scripts, Selection export sync, the bare-identifier `ReferenceError`
  guard, and body `onload`. T125 adds CSS transition/`transitionend` dispatch
  into the realm, linear DOM reconciliation, and OS-TLS entropy seeding for
  document fetch. T129 adds stable `document.fonts` settlement with host font
  injection, host layout metric binding during settlement, animation
  keyframe/easing and `listStyleImage`/`display` cascade sampling exported to
  the host document, hit-testing/dom-sync exports, and `std.sys.Threads`
  propagation through the public render entry points and callers. T137/T144
  add nested-frame `contentDocument`/`contentWindow.document` mutation
  helpers (`install_nested_frame_documents`/`frame_document_html`),
  `@color-profile` ICC source collection/application, and `layout_host.blood`
  (6 layout-host tests): the synchronous `Realm.set_layout_handler` query
  handler built from one host layout snapshot before evaluations that mention
  geometry/hit-testing/CSSOM/viewport/font APIs, covering scripted rects/
  client rects/offsets/styles/viewport/closed-shadow hit retargeting/font
  checks/font-ready settlement. Adaptations:
  - `Document` is affine (`GcHeap` with function-pointer type ops); it lives in
    `RuntimeDomHost.shared.documents` and is reached through a copyable
    `DocumentRef` token plus callback/view accessors instead of
    `Rc<RefCell<Document>>`. Views use a concrete `RuntimeView` enum instead of
    `Box<dyn DocumentView>`.
  - `WindowProxy` synchronizes the host tree through `dom_sync.blood` around
    `eval`, timers, rendering updates, script collection/drain/load/error
    paths, host trust events, and trusted `DOMContentLoaded`/`load`; remaining
    host seam gaps are same-evaluation mutation-then-layout reads (the
    snapshot is rebuilt only at the next evaluation boundary),
    `Element.animate`/`listStyleImage` animated computed styles retaining the
    VM fallback, FontCheck without glyph-coverage shaping, pseudo-element CSSOM
    beyond `::before`/`::after`, shell animation/timeline cascade and
    animation-event dispatch into JS, stateful `ConsoleHost`/`WebStorageHost`
    callbacks, and nested `contentWindow` exposing only `{document}` (no full
    child Window realm or cross-origin isolation).
  - Selector queries mentioning `:has-slotted` use a guarded projection
    (`StyleElement.new_guarded`) for selector query projection; the underlying
    flattening matcher fix now lives in `ae-style`/`ae-render-tree`.
  - Shared mutable state that is `Storable` uses `std.hot` cells.
- **`ae-embed` (21 local tests; 26 picked scoped including transitive tests):**
  complete embedding API and live-document CDP DOM bridge.
  `Embed` owns `RuntimeDomHost`; CDP `DOM.*` commands are answered directly and
  other commands delegate to `ae.devtools.Session<NoDocument>`. `ViewDelegate`
  is a generic bound (no trait objects); `WebView.embed_mut` becomes
  `with_embed_mut(body)` because Blood has no mutable-reference return type.
  `Embed` synchronizes snapshots through `dom_sync.blood` around eval, document
  scripts, timers, and host events; `run_document_scripts` executes classic
  scripts, publishes named windows, fires trusted `DOMContentLoaded` + window
  `load`, and exports tree/style/shadow/form/canvas updates. `fire_mouse_event`
  dispatches trusted mouse events and honors `preventDefault`. T143 exposes
  script fetch host-handler/queue bridge hooks (`set_fetch_handler`,
  `install_script_fetch_bridge`, `script_fetch_pending`,
  `settle_script_fetch`) while `ae-embed` itself stays transport-agnostic and
  does not bundle an HTTP client. Remaining gaps: same-evaluation layout-backed
  geometry/CSSOM cascade reads, `Element.animate`/`listStyleImage` VM fallback,
  full custom-element upgrade/WAAPI, full child Window realm, no headed OS
  window, `heap_stats` reports the arena fixed reservation/zero collection
  counters. Rust crate-root re-exports are absent; callers use `ae.agent.*`
  and `ae.gc.*`.
- **`ae-devtools` (11 tests):** `Session<B>` carries `DocumentBridge` as a type
  parameter with `NoDocument` default; `attach_document` consumes and returns
  `Session<C>`; `Session.install_dom` installs the arena DOM platform;
  `Session.fire_mouse_event` dispatches trusted mouse events into realm
  listeners. Complete CDP/BiDi command coverage in crate scope; WebDriver
  Classic, Perfetto, and the rest of CDP are absent as in the Rust crate.
  Unbound-identifier guards are applied on eval (compound missing-global reads
  still follow arena behavior).
- **`ae-shell` (46 tests):** interactive browser, chrome, replay, geometry,
  CLI, and native window pump are ported, with `allow_ffi: true` grants on
  `ae-appkit` and the GPU packages and `MetalFfi`/`VulkanFfi`/`AppKitFfi`
  provided at `main`/test roots; it declares `entry: "ae.shell.main"`.
  Adaptations: no `Arc`/`Rc<RefCell<_>>`/trait objects
  (concrete `RecordingDelegate`, `std.hot` boxes, `Vec` frame map); native pump
  drives AppKit per-slice via the documented bridge selectors; the stretchy
  re-present fallback when a handler does not present after resize is omitted
  (handlers always present); T87 snapshot sync gives page scripts trusted
  click listeners, `clientX`/`clientY`, and `preventDefault` cancellation, with
  real dispatch results propagating into focus/checkbox/radio/link/form
  handling; realm-isolation probes use `globalThis.*`; CLI tests call
  `shell_run` in-process; the two Rust `#[ignore]` WindowServer smoke tests are
  omitted. T143 adds seeded interactive HTTPS GET/POST navigation and script
  loading. Remaining limits are same-evaluation layout-backed script geometry,
  fetch host transport, and full animation timeline/cascade and custom-element
  upgrade reactions.
- **`ae-shell-headless` (189 tests plus 1 skipped manual `regenerate_goldens`
  helper; 162/162 active Rust functions represented):** complete CLI/render pipeline
  and
  deterministic PNG encoder; T87 unblocked 10 scripted DOM integration tests
  and runs scripts against the live document with trusted `DOMContentLoaded`/
  `load`, canvas pixels/forms/shadow roots/stylesheets, dynamic inline scripts,
  `document.currentScript`, `window.onload` style mutation, and shadow
  stylesheet list identity/disabling. T97 ported serve-stdin/binary CLI cases,
  script `fetch()` through `OpenedLoader`/`NetLoader`, dynamic external classic
  script loading (deferred and dynamic), nested static `iframe`/`object` child
  viewport rasterization, Selection export sync, vendored WPT selection/filters
  fixtures, network page/fetch/redirect/external-resource tests, 100 top-sites
  cases in 20 batches plus the daily-driver smoke test, shadow closed-root
  painting with host-side `elementFromPoint` adaptation, and exact byte-equality
  golden tests. T125 ported the six remaining `render.rs` cases (XHTML inline
  script, inline rAF paint, opacity transition/`transitionend`, script-built
  element list, decoration face offsets, 32-frame animation-loop single-cascade
  invariant) and the live `https://example.com/` render case, and added CSS
  transition/`transitionend` dispatch into the realm, linear DOM reconciliation,
  and OS-TLS entropy seeding for document fetch. T129 closed Font Loading, Web
  Animations, and concurrent prefetch: stable per-document `document.fonts`
  `FontFaceSet`/pending `ready` settlement with host layout metric binding and
  host font injection for `font_ready`; easing/property-indexed keyframes/
  `currentColor`/`listStyleImage` animation cascade sampling and cascade-aware
  `getComputedStyle.listStyleImage` for both `list_image` tests; and a bounded
  worker-thread prefetch bucket pool with per-worker HTTP clients, shared cache
  merge, and `std.sys.Threads` propagation through `render_html`,
  `render_xhtml`, `render_url`, `render_live_document*`, and their callers for
  the concurrent `network_prefetch` test. `:has-slotted` flattening
  semantics are fixed in
  `ae-style`/`ae-render-tree`; `web_animation_paint.blood` was renamed
  `web_animation_paint_tests.blood` and the production workspace loader was
  fixed so `blood run xtask -- status` works. T137/T144 port seeded HTTPS
  subresources/prefetch/script/document fetches and wire the synchronous
  layout-query handler with host layout snapshots (geometry/offsets/client/
  scroll/CSSOM styles/hit testing/closed-shadow retargeting/viewport/font
  checks/font-ready), adding 6 runtime layout-host tests and un-adapting static
  scripted hit-test/fieldset/CSSOM-view/closed-shadow/generated-text cases;
  T137 adds nested-frame `contentWindow`/`contentDocument` mutation and parent
  `onload` bridging plus `@color-profile` ICC prefetch/parse/application; T143
  adds seeded interactive shell HTTPS GET/POST/script loading and embed script
  fetch hooks. Documented gaps:
  - `ae-embed` scripts/CLI eval use `WindowProxy.eval` over the arena VM DOM
    platform instead of the Rust CDP session; bare unbound identifiers now raise
    `ReferenceError`, and serve-stdin/JSON-RPC line tests pass.
  - Layout-backed script reads use a per-evaluation host snapshot: static
    scripted rects/client rects/offsets/client/scroll/`getComputedStyle`/
    `elementFromPoint`/`elementsFromPoint`/viewport/`document.fonts.check`/
    `document.fonts.ready` work through the handler, but a mutation followed
    by a read inside the *same* evaluation observes the pre-evaluation
    snapshot (the next host sync refreshes it); `Element.animate`/
    `listStyleImage` keep the VM fallback; `document.fonts.check` is a
    family/generic availability check without glyph-coverage shaping; and
    pseudo-element CSSOM covers only `::before`/`::after`.
  - Nested frame script bridge is a document-mutation bridge, not a full child
    realm: loaded `iframe`/`object` children (including `srcdoc`, file, and
    HTTP sources) expose script-visible `contentDocument` and
    `contentWindow.document` backed by an arena `DOMParser` child document,
    parent `f.onload` handlers dispatch before document `load`, mutations
    serialize back into child rasterization, and `f.style.display` toggles are
    preserved; `contentWindow` exposes only `{document}` (no child Window
    navigator/location/event APIs or cross-origin isolation), child classic
    scripts still run in the child render pass, and XHTML is imported and
    walked rather than streamed.
  - Network prefetch is bounded-parallel using worker threads; the live
    external network `example_domain_renders_a_png` case is ported (requires
    external network access when run); the skipped `regenerate_goldens`
    maintenance helper writes `testdata/golden` when run manually;
    `@color-profile` ICC prefetch/parse/application is implemented for file and
    network loaders with a capability-holding loader; `ae-embed` remains
    transport-agnostic. Remaining unported test variants are listed with
    reasons in
    [`../crates/ae-shell-headless/PORT_STATUS.md`](../crates/ae-shell-headless/PORT_STATUS.md).
- **`ae-testing` (285 tests):** complete harness surface (ratchet, Test262,
  WPT DOM/WASM, HTML5lib, URL suite, wasm suite/WAT, perf, repeatability,
  oracle, IPC fuzz, startup, idlharness, CLI bins) with adaptations:
  - Trait objects become generic executor bounds; owned executors replace
    `Rc<RefCell<_>>`; maps/sets are explicitly sorted where Rust iteration order
    was observable.
  - Single-threaded deterministic runners replace OS thread scopes/pools; `jobs`
    selection/clamping semantics preserved; available parallelism defaults to 1.
    T129 propagates `std.sys.Threads` through test/runner callers of the public
    headless render entry points (`std.sys.Threads.Live` is provided by tests
    and `cli.headless.main`).
  - `ipc_fuzz` classifies structured errors as `Rejected`; panic paths are
    retained as enum variants for API compatibility but never expected.
  - Committed fixture slices under `testdata/` replace untracked `.corpora`:
    `wpt-dom/`, `wpt-dom-external/`, `wpt-wasm/`, `wpt/css/selectors/`, and
    `idlharness/`. Other crates also vendor slices under `testdata/`.
  - T87 made the curated WPT DOM fixtures run over real arena DOM wrappers:
    T145 raises them to 20 PASS / 3 deliberate FAIL / 0 UNSUPPORTED (the three
    FAIL rows are deliberate failure-reporting fixtures in
    `reported-failures.html`; Worker/WebSocket are now implemented); corpus
    `fetch()` stays host-lexical because the stateful `FetchHost` cannot
    capture `std.sys.Fs`. The WPT DOM prelude evaluates a `var`→`let` copy as a
    workaround for arena function-local `var` behavior; harness rows are
    collected field-by-field because JSON enumeration drops `name` and an
    inline result loop hangs.
  - WebAssembly replay/import/externref/tag limits keep `wpt_wasm` and
    idlharness rows honestly classified where surfaces are incomplete. T97
    closed the test262 executor module-data wiring: module graphs preload
    through `Realm.set_module_source_data`/text/JSON/byte data; the host prelude
    supplies `$262` and cooperative `Atomics.wait`/`notify`/`waitAsync`
    fallbacks, and the agent runner compiles rewritten generator callbacks
    through `eval` because `Function` rejects dynamic bodies.
  - WAT runner reports `Unsupported` for cross-agent shared-memory threads;
    `perf` uses a deterministic in-VM DOM model when no host DOM bridge exists;
    `startup.sample_spare_assign` drives `IsolatedSession` because the Blood
    `RendererPool` is linear and has no public shutdown.
  - The main-checkout `idlharness` additions are included with committed
    fixtures under `testdata/idlharness/`.

## Fuzz harnesses (`fuzz`)

The workspace `fuzz` package is a Blood 0.0.26 port of the Rust fuzz targets
with **101 tests** and **26 seeded targets** (7 original Rust-mirrored targets
plus 19 extended Blood-only targets). It is a deterministic/invariant parity
harness, not a libFuzzer replacement:

- The original seven: `css_parse`, `html_parse`, `ipc_schema_decode`,
  `js_parse`, `url_parse`, `wasm_decode` (deterministic totality/invariant tests
  plus `(seed: u64, mut t: std.Tape)` totality test each), and `jit_diff`
  (full differential runner: SplitMix64 case streams, expression generator,
  Tier 0 vs Tier 1 comparison, NaN payload accounting, deopt counting,
  minimization, option parsing, CLI `main`; `JitOracle` calls `ae.jit.emit`
  under `provide { std.sys.Random.Fixed }`, plus a tape-driven expression
  generator seeded test).
- The 19 extended Blood-only targets: `codec_image_decode`,
  `text_font_linebreak`, `encoding_decode`, `xml_parse`, `regex_parse`,
  `shader_parse`, `net_tls_x509_decode`, `net_quic_h3_decode`,
  `css_selector_match`, `net_http1_h2_decode`, `net_mime_cookie_decode`,
  `pdf_extract`, `webidl_parse`, and T140's `codec_exif_meta`,
  `text_color_tables`, `net_proxy_decode`, `net_dns_decode`,
  `net_ocsp_crl_decode`, and `pdf_filter_chain`. Each takes raw bytes (lossy
  UTF-8 where text), validates structural invariants on accepted results, and
  has deterministic edge tests plus a `(seed: u64, mut t: std.Tape)` seeded run.
- `blood test fuzz --fuzz 8` runs all 26 seeded targets for 8 cases each and
  skips the 75 non-seeded tests (`picked=26 executed=26 passed=26 failed=0
  skipped=75 refused=0`). The Rust `fuzz/` Cargo workspace remains the
  authoritative libFuzzer harness definition. See
  [`../fuzz/README.md`](../fuzz/README.md) for the full mapping.

## Clean-room code, data, and codecs

| Crate | What is ported | Honest limits |
| --- | --- | --- |
| `ae-encoding` | Full WHATWG label resolution, BOM sniff, 1024-byte HTML meta prescan, encoding-change algorithm, streaming decoders/encoders for UTF-8/UTF-16, all single-byte encodings, Shift_JIS, EUC-JP, Big5, GBK, gb18030 (two/four-byte ranges and GB18030-2022 overrides), EUC-KR, and ISO-2022-JP; tables/vectors regenerated from `encoding_rs` 0.8.44; `TextEncoder` | No known WHATWG encoding decoder gap; clean-room tables/state machines are not externally audited |
| `ae-url` | WHATWG URL parser/setters, IPv4/IPv6, IDNA/UTS46, Punycode, PSL, origins, `URLSearchParams`; embedded Unicode 18.0 IDNA/NFC tables and latest PSL (10,637 rules); embedded full WPT corpora: 2,675 IdnaTestV2 rows, 976 urltestdata rows, percent-encoding rows, 93 toascii rows; Verus/Kani models mirrored as tests | Corpus snapshots are embedded rather than live WPT runs; no known row failures in the embedded corpora |
| `ae-regex` | ECMA-262 16th edition parser, prioritized NFA with memoization, explicit-stack backtracker, class sets, Unicode 17 tables (ICU4X 2.4 + Unicode 17 deltas), emoji sequences, `v`-mode sets | Unicode data version is 17.0.0; no known parse/regex gap beyond the reference's own scope |
| `ae-text` | Face parser: cmap 4/12/14, metrics (`hhea`/`OS/2`/`post`/`hmtx`), simple and composite `glyf` outlines, `gvar` outline interpolation and phantom metric deltas, `fvar`/`hvar`/`mvar` variation deltas, CFF/CFF2 charstrings (INDEX/DICT/FDSelect/subroutines/CFF2 blends), fixed-point Type 2 arithmetic (FreeType-compatible rounding), legacy `seac` (rejected for CID-keyed), charsets/encodings, glyph names, GSUB types 1–6/8 + extension 7, GPOS types 1–8 + extension 9 (reverse chaining, cursive, mark-to-base/ligature/mark, contextual/chaining formats, FeatureVariations 1.0/1.1 including FeatureLookups, ppem VariationIndex/device adjustments, lookup flags), GDEF classes/mark sets/ligature carets with Device/VariationIndex and CaretValue format 2 `glyf` outline point indices, UAX #9 bidi, UAX #14 line breaking (Unicode 16 default LB rules with CSS `line-break`/`word-break`), UAX #29 grapheme clusters, Thai/Lao/Khmer/Burmese dictionaries, builtin fonts, font matching, filesystem font discovery, T136 COLR v0 base glyph/layer records and CPAL v0/v1 palette APIs (malformed fail-closed), opt-in macOS CoreText FFI | No AAT tables (`morx`/`kerx`); COLR v1 paint graphs/CPAL labels not interpreted; no SVG/bitmap color fonts; CFF `random` deterministic per glyph; CFF/CFF2 outlines have no format 2 caret point numbering; SA dictionaries are small curated lexicons; `shape_text*` defaults `ppem = 0`; Device handling covers GPOS/GDEF carets, not every legacy table (BASE/JSTF/MATH); CoreText live FFI unverified in committed suite |
| `ae-codec` | Bounded zlib/gzip inflate; PNG grayscale/RGB/indexed/gray+alpha/RGBA at 1/2/4/8/16-bit including Adam7 interlacing, per-pass filters, `tRNS` native precision, `eXIf` orientation extraction/application, `iCCP` extraction, and animated PNG API (`png_decode_animation`/`PngAnimation`/`PngFrame`, `acTL`/`fcTL`/`fdAT` validation, default-image participation, source/over blending, disposal none/background/previous, delays/loops/orientation, still PNG one-frame animation); baseline/progressive 8/12-bit JPEG plus lossless Huffman (SOF3 predictors 1–7, point transforms), Exif orientation 1–8, ICC APP2; GIF first-frame decode plus animated GIF API (compositing/disposal 0/1/2/3/loop metadata); WebP lossless/lossy/extended with VP8 loop filter, bilinear chroma upsampling, ALPH filtering, ICCP extraction, Exif orientation, and animated WebP API (blending/disposal, optional ANIM background fill); ICC matrix RGB profile parsing/matrix/curves; T136 full Exif/TIFF metadata extraction from JPEG/PNG `eXIf`/WebP EXIF (IFD0/Exif/GPS/Interop; all standard TIFF value types; caps/loop protection; malformed fail-closed) | IFD1/thumbnail Exif not traversed and unknown TIFF types skipped; default `decode_image` only decodes the default/first GIF/WebP/APNG frame (animation APIs expose all frames); JPEG rejects CMYK/YCCK, arithmetic-coded, and hierarchical frames; WebP ANIM background fill is opt-in; PNG unknown critical chunks remain typed errors; ICC supports only RGB matrix display profiles (`mntr`/`spac`), others return typed `Unsupported` |
| `ae-storage` | IndexedDB-shaped stores/indexes/ranges/cursors/transactions; OPFS file map; Web Storage; Cache API; durable partition images with fsync/rename/checksum; WebCrypto service primitives (SHA digests, HMAC, HKDF, PBKDF2, AES-GCM/CBC/CTR/KW, Ed25519, X25519, ECDSA P-256/P-384/P-521, RSA-OAEP/PSS/PKCS1-v1_5); WebAuthn software authenticator; FedCM mediation; gated devices | Crypto primitives are unaudited (see [SECURITY.md](SECURITY.md)); JS `crypto.subtle` in `ae-js-vm` bridges the broad surface with a deterministic per-realm CSPRNG default and AES-KW/AES-GCM/AES-CBC/AES-CTR/RSA-OAEP wrapping, emits JWK export metadata for secret/public/private keys, and rejects cross-algorithm mismatches; WebAuthn is a test authenticator, not a platform dialog; FedCM requires embedder mediation; service-level algorithm normalization/JWK/JS exception mapping are outside `ae.storage.crypto` |
| `ae-storage-kv` | MVCC B+ tree, snapshots, copy-on-write transactions, conflict detection, forks | Rust `Arc` sharing replaced by owned tree copies with identical observable semantics; memory/perf characteristics may differ |
| `ae-pdf` | Classic xref tables, incremental `/Prev` chains, PDF 1.5 xref streams (`/W`/`/Index`), indirect xref `/Length`, object streams (`/N`/`/First`), hybrid `/XRefStm`, filter chains (Flate/LZW with EarlyChange/ASCIIHex/ASCII85/RunLength plus T138 `DCTDecode` JPEG via `ae-codec` canonical straight RGBA8), TIFF predictor 2 and PNG predictors 10–15, page-tree content-stream text extraction (`Tj`/`TJ`/`'`/`"`/`T*`/`Tf`/`Do`) and text over DCT image XObjects, inherited page/resources, safe inline image (`BI`/`ID`/`EI`) skipping, StandardEncoding/MacRomanEncoding tables and indirect `/Encoding` dictionaries, `/Differences` glyph names, direct and T138 named `/Properties` `/ActualText` replacement (page and Form resources), Form XObject recursion (depth 8) with ignored `/Matrix` | Inline-image pixels and image XObjects are not decoded for text extraction; DCT returns canonical RGBA8 rather than ColorSpace-specific samples; simple fonts without `/Encoding` use WinAnsi fallback; Type0 without `ToUnicode` decodes 2-byte scalar codes without CID/CFF maps; JPX/CCITTFax/JBIG2/Crypt filters typed `Unsupported`; no rendering, encryption, linearization, or remote fetch; caps `MAX_PDF_BYTES` 8 MiB and decompressed streams |
| `ae-xml` / `ae-xslt` | Streaming namespace-aware XML 1.0/XHTML parser; XPath 1.0 and XSLT 1.0 over the strict tree (paths, predicates, functions, templates, modes, vars, AVTs, copy, sort, keys) | XSLT recursion backstop 16,384 and cycle detection; T142 bounds XPath parser (`MAX_PARSE_DEPTH` 256) and evaluator (1024) recursion so deeply nested expressions return typed errors instead of overflowing the Linux stack; no XSLT 2.0/XPath 2.0 features (matches reference crate scope) |
| `ae-shader` | WGSL/GLSL ES 3.00 parsing, semantic/type validation, MSL 3.x and SPIR-V 1.5 emission; T141 valid interface variables (all statically-used globals incl. helper-call closure), missing-interface/merge-placement validation, `FragCoord`/matrix-decoration/scalar-`mix` fixes, `spirv-val vulkan1.2` clean samples | Compiler/validator only; execution runs through the `ae-gpu` portable `Device` (native Metal on macOS when `MetalFfi` is provided; native Vulkan via `VulkanDevice`/`VulkanFfi`; `software.blood` retained as a helper module only), not native drivers directly from the shader crate |
| `ae-specgen` | JSON, WebIDL parser, SHA-256, embedded spec snapshots, deterministic HTML/CSS/WebIDL/AAM emitters and manifest | Emitted tables/manifest validated byte-identical to the Rust reference during the port; outputs are Rust-shaped source text because the crate's contract is spec-table generation |
| `ae-paint` / `ae-raster` / `ae-compositor` | Property trees, display list lowering, CPU rasterizer with fractional coverage, hybrid GPU paths, tiling/schedule/present | Portable `Device` routes Metal to the native macOS driver when the `MetalFfi` capability is provided and Vulkan to native `VulkanDevice` when `VulkanFfi` is provided (with `needs` propagated through raster/paint/compositor/webgpu/shell, no silent software fallback; typed `BackendUnavailable` off Linux/missing libvulkan); `software.blood` is retained as a helper module only; live lavapipe Vulkan compute verified on x86_64/aarch64 Linux (no physical GPU, non-coherent paths untested, many live features unverified). T95 fractional-edge parity makes the shell-headless `inline.png`/`block.png`/`flex-grid.png` goldens byte-exact |

## Other reference-scope limits

These are not Blood-port regressions; they are limits of the corresponding Rust
crate that the port preserves deliberately:

- **`ae-dom`:** not implemented and not stubbed — `document.all`, manual slot
  assignment, declarative shadow adoption, focus delegation, node iterators,
  `Attr` wrappers (`createAttribute(NS)` returns data not nodes), `AbortSignal`
  listeners, trusted-event legacy aliases, running a custom element constructor
  as JavaScript `this`; `EditContext`, `execCommand`, `designMode`, and the
  AppKit `NSTextInputClient` binding are absent.
- **`ae-extensions`:** does not claim uBlock Origin, 1Password, React DevTools,
  or Vimium load or pass; no declarative-rule count cap.
- **`ae-audio`:** CPU gain-and-sum graph plus T139 scalar-per-source `AudioParam`
  automation timeline and automated graph mix; no device output, AudioNode
  graph/clock, or `cancelAndHoldAtTime`.
- **`ae-webnn`:** CPU tensor graph up to 4,096 elements and 32 nodes with T139
  `sub`/`mul`/`div`/`sigmoid`/`tanh`/`softmax` and bounded `matmul`; no
  CoreML/BNNS/Metal, broadcasting, rank above 2, model formats, or
  quantized/integer tensors.
- **`ae-webrtc`:** in-process SDP/ICE/loopback data message plus T139 RFC 5389
  STUN codec and RFC 8445 ICE candidate parsing/host priority; no sockets,
  DTLS, SRTP, SCTP, TURN, ICE connectivity-check exchange, or external
  STUN/TURN interop tests.
- **`ae-workers`:** in-process queues/frame clock with T139 shared/service
  worker client disconnect/remove/count/scope helpers; not OS threads, JS
  realms, or a display; service worker claims only existing clients after
  activation.
- **`ae-devtools`:** CDP subset plus BiDi `script.evaluate`; no WebDriver
  Classic, Perfetto, or full CDP.
- **`ae-shell`:** Wayland adapter does not provide a native Linux window; only
  macOS arm64 has a native window path.
- **`ae-renderer` / `ae-sandbox`:** default Linux kernel enforcement is
  `PR_SET_NO_NEW_PRIVS` only (opt-in `LinuxSandboxFfi` seccomp/Landlock bridge
  was live-probed on native aarch64 Docker in T138 for seccomp `EPERM` and
  Landlock apply; x86_64 seccomp only under qemu emulation; namespace rules
  remain a policy model); Linux arm64 native verification is recorded for the
  suite/probes but not every feature.
- **`ae-gpu`:** native Metal is macOS arm64 only; native Vulkan is
  Linux-only at runtime (portable `Device` returns typed `BackendUnavailable`
  elsewhere/missing libvulkan) and is live-verified only on lavapipe
  (x86_64 Ubuntu 24.04 and native aarch64 Docker compute; no physical GPU,
  non-coherent paths untested, many features unverified). Native Vulkan
  graphics/texture/render-pass entries remain typed milestone errors matching
  Rust.
- **`ae-pdf`:** text extraction only (with forms/font decoding, safe
  inline-image skipping, direct/named `/ActualText`, DCT image decoding for
  text passes, and Standard/MacRoman encoding tables); no rendering, image
  pixel consumer, or encryption.
- **`xtask` (22 tests):** the Blood package is a port of the Rust xtask CLI
  plus the Blood-native `xtask status` audit. Its `verify`/`perf` commands shell
  out to Cargo/Node for the **Rust** workspace gates, and `ledger` scans Rust
  crate sources; it is not the Blood Engine verification runner for
  check/test/lint (use `blood check`, `blood test`, `blood lint` for Blood
  Engine). The T97 loader fix makes `blood run xtask -- status` work through
  the workspace loader; its pure unit tests also pass.
- **`fuzz`:** the Blood package mirrors deterministic totality/invariant and JIT
  differential checks across 26 seeded targets; the Rust libFuzzer `fuzz/`
  workspace remains authoritative for coverage-guided fuzzing.

## Recommended follow-up order

1. Continue `ae-js-vm` in focused increments for the remaining gaps:
   same-evaluation mutation-then-layout reads (or explicitly documented
   evaluation-boundary snapshots), `Element.animate`/`listStyleImage`
   layout-handler sampling, glyph-coverage font checks, pseudo-element CSSOM
   beyond `::before`/`::after`, full form encodings/`formStateRestoreCallback`/
   scoped registries/custom-element timing, single-threaded Workers extending
   to module scripts/`importScripts`/`WorkerLocation`, a bundled WebSocket TCP
   transport option, externref GC sweeping, CSPRNG/Random propagation into
   WebCrypto and RSA key limits, Intl/Temporal DST disambiguation and segmenter
   dictionaries, stream byte/BYOB edge cases, ShadowRealm host `$262`
   source-phase hooks, and weak-sweep cell reclamation/JIT hooks. Re-run the
   full `blood check && blood test` after each increment because adapted tests
   assert current arena behavior and `ae-testing`/`ae-jit`/shell tests may need
   expectations updated.
2. Continue shell/headless/embed seams: same-evaluation mutation-then-layout
   reads, `Element.animate`/`listStyleImage` layout-handler sampling,
   full child Window realms and cross-origin isolation for nested frames,
   XHTML streaming, FontCheck glyph coverage, and transport-agnostic embedding
   with host-supplied HTTP transports; keep the `ae.runtime.dom_sync` snapshot
   bridge and `Realm.set_layout_handler` aligned with arena DOM/platform
   changes and keep `std.sys.Threads` wiring in render entry points and roots.
3. Extend live Linux verification beyond lavapipe compute: physical Vulkan GPU
   hardware, non-coherent flush/invalidate paths, renderer/texture/render-pass
   implementations when they land, and more live Linux features; keep pure-Blood
   `software.blood` as the helper path and treat the
   Metal/AppKit/Vulkan/Keychain/CoreText/sandbox C shims as native attack
   surfaces.
4. Harden and interop-test `ae-net` TLS 1.3/X.509/QUIC/HTTP/3 and encrypted DNS
   against external stacks beyond the T135 loopback OpenSSL 3.6.3 TLS
   1.3/HTTP/1.1 probes, audit the clean-room crypto and deterministic signers,
   and close the documented gaps: non-macOS/default keychain verification,
   revocation auto-refresh/in-handshake fetch policy, HTTP/2 early data, full
   RFC 9002 framing/pacing and time-based key rotation, HTTP/3 dynamic QPACK
   ack heuristics and dynamic push-promise paths, system resolver
   integration/DNSSEC/TSIG/EDNS policy, PAC fetching/in-client evaluation,
   Digest/NTLM/Negotiate proxy auth, proxy TLS resumption/0-RTT, DoQ/plaintext
   resolver proxies, and MASQUE/CONNECT-UDP/H3-over-proxy; keep the
   proxy/DoT/resumption loopback coverage and add external interop tests.
5. Extend the T138 live aarch64 seccomp/Landlock probes to x86_64 native Linux
   and the remaining NetworkBroker/DisplayBroker categories and kernel-side
   `ENOSYS`/`EOPNOTSUPP` paths; keep the default `PR_SET_NO_NEW_PRIVS` warning
   accurate.
6. Continue focused per-package `blood lint` cleanup on behavior-sensitive code
   and non-test source from the current 76 intentional findings (`errors=0`,
   46 warnings, 30 advice; measured on current main at this snapshot; see
   [TESTING.md](TESTING.md#lint-status)); T146 removed all non-intentional
   findings without lint config disables.
7. Re-validate clean-room parsers/codecs against pinned Rust corpora where
   feasible (url/IdnaTestV2, WPT CSS syntax/selectors/cascade, html5lib, MIME
   types, encoding, codec/text/PDF fixtures) and record results in package
   `PORT_STATUS.md` files; keep `blood test fuzz --fuzz 8` in the loop for
   decoder/JIT changes.

## Current verification context

The macOS arm64 snapshot on current main through T146 is 4,574 passed /
0 failed / 5 skipped / 0 refused (`blood check` ok; `blood test fuzz --fuzz 8`
26 seeded targets passed with 75 skipped; `blood lint --json` 0 errors, 46
warnings, 30 advice = 76 intentional findings; `blood run xtask -- status`
0 violations). A separate live x86_64 Ubuntu 24.04 full run on the latest
merged tree (before the final lint-only T146 and layout `for-else` commits)
reported 4,542 passed / 0 failed / 37 macOS-only skips / 0 refused, plus
lavapipe Vulkan compute and aarch64 seccomp/Landlock probes. See
[STATUS.md](STATUS.md) and [TESTING.md](TESTING.md).

## See also

- [STATUS.md](STATUS.md) — verification snapshot and coverage.
- [CRATE_MAP.md](CRATE_MAP.md) — crate-by-crate mapping and status.
- [ARCHITECTURE.md](ARCHITECTURE.md) — how the adaptations fit together.
- [SECURITY.md](SECURITY.md) — security implications of the gaps above.
- [TESTING.md](TESTING.md) — commands, fuzz harnesses, skips, fixtures, lint.
- [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) — release verification flow.
- [`../fuzz/README.md`](../fuzz/README.md) — fuzz target mapping.
- [`../crates/ae-js-vm/PORT_STATUS.md`](../crates/ae-js-vm/PORT_STATUS.md) and
  the other 19 package `PORT_STATUS.md` files — primary package-level records.
