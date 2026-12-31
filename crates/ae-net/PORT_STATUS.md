# ae-net Blood port status (T30b + T76 + T81 + T85 + T89 + T92 + T100 + T102 + T105 + T108 + T114 + T119 + T123 + T127 + T130 + T135 + T151 + T172 + T185 + T190 + T194 + T203 + T215 + T228 + T260 + T275)

This edition keeps the pre-existing tests passing, retains T76/T81/T85/T89/T92
coverage, and now runs **490 tests** (490 passed in `blood test crates/ae-net`). T260 adds real per-hop fetch timing metadata (`FetchTiming`) and loopback/TLS timing assertions. T228 closes the `Content-Encoding: br` gap: `HttpClient` advertises `gzip, deflate, br`, decodes Brotli via `ae-codec.decompress_brotli` under the 256 MiB response cap, reports malformed/oversized/unsupported codings as typed `ClientError.ContentDecoding` (gzip/deflate/br), and the raw TLS DoH body decoder now also accepts `br` within the 65,535-byte DNS-message bound (see the T228 section below). T215 closes the T203 residual cache/service polish gaps: RFC 5861 §4 `stale-if-error` fallback on 5xx and network errors, bounded deterministic SWR refresh queue with per-attempt telemetry and `NetworkService.pump` auto-draining, per-entry SHA-256 digests in `index.bin`, and disk persistence/promotion of incomplete partial sets (see the T215 section below). T203 adds the two-tier disk cache, memory byte-budget LRU, deterministic stale-while-revalidate queue, cookie disk persistence, No-Vary-Search disk/partial lookup, and multipart 206 decomposition (see the T203 section below). T194 adds the Blood polled `NetworkService`, `H2Pool`, resolver coalescing, shared cookie loader, disk-cache hooks, and 27 service tests. T190 ports the feasible upstream `ae-net` network-core deltas from `80d9660b`: SVCB/HTTPS DNS parsing/candidate ordering/cache, HTTP/2 protocol/window/GOAWAY fixes, H3 SETTINGS validation, HTTP/1.1 64 KiB header lines, MIME groups/PNG minimization, CSP/CORS security fixes, and client H2 upload/1xx/retry/address-interleaving behavior. T185 adds NET-08 network privacy/state parity (disk-persistent cache snapshots, HSTS persistence, No-Vary-Search, code cache, RFC 9110 byte ranges/206 partial cache, Clear-Site-Data enforcement, and the cookie same-site/third-party policy model). T172 adds NET-12 TLS completion/hardening parity (typed certificate error classification, strong-crypto chain checks, CT SCT parsing/verification, CRLite cascading Bloom filters, partition-isolated session/KX-hint store, certificate exceptions/interstitials, ECH config/policy/acceptance, and client-certificate import/resolver selection).
T151 makes certificate issuer verification the default on every product TLS
path: `HttpClient.new`, `HttpClient.new_with_system_entropy`, encrypted DNS
resolver defaults, HTTPS proxy defaults, and default CRL/OCSP revocation
fetches load the platform PEM trust bundle and verify the peer issuer chain
(hostname + validity + trust anchors), failing closed with typed TLS errors
when the bundle is missing or the issuer is untrusted. The low-level
`client_config` builder remains structural-only for explicit test/pinning
scaffolding and is not called by any product path.
T135 adds dedicated proxy TLS trust configuration (`ProxySettings.tls_config` /
`ProxySettings.with_tls_config`, client-level `HttpClient.with_proxy_tls_config`
override, and proxy-aware pool identities), IPv6 CIDR bypass matching, DoT
resolver proxying through HTTP/HTTPS/SOCKS5 CONNECT tunnels
(`ResolverOptions.dot_proxy`, including reuse), and loopback OpenSSL 3.6.3 CLI
interoperability probes (Blood client against `openssl s_server`, `openssl
s_client` against a Blood TLS server, TLS 1.2 rejection, wrong-pin rejection);
see the T135 section and verification evidence below.
T130 adds `https://` (TLS) proxy support: HTTPS proxy URL parsing/default port
443, TLS 1.3 connection to the proxy with proxy-host SNI, HTTP CONNECT over
that TLS tunnel for both plain HTTP and HTTPS targets, and nested TLS-in-TLS
for HTTPS targets, with loopback tests (see the T130 section below).
T127 adds SOCKS5 proxy transport support (RFC 1928/1929 no-auth and
username/password auth over CONNECT tunnels for plain HTTP, HTTPS, and DoH),
`socks5://`/`socks5h://` proxy URL parsing, and IPv4 CIDR / port-wildcard bypass
rules; see the T127 section below. T123 adds real HTTP proxy transport support
to `HttpClient` (plain HTTP absolute-form forwarding and HTTPS CONNECT tunneling
with Basic proxy auth, typed proxy errors, bypass rules, proxy-aware
`ConnectionKey` identities, and `ResolverOptions.doh_proxy` DoH routing); see
the T123 section below.
T119 adds OCSP request `requestorName` encoding, OCSP response nonce
extraction/echo/freshness verification and verified fetch helpers, per-plan TLS
config wiring (`X509RevocationRefreshPlan.with_client_config` and
`ServerConfig.refresh_client_auth_revocation_material_from_network_with_config`)
with pinned-trust loopback tests, DoT and HTTP/1.1 DoH TLS session-resumption
loopback tests, automatic EDNS(0) OPT attachment via `ResolverOptions`, and
`ClientConnection.collect_session_tickets`; see the T119 section below.
T114 adds opt-in HTTP/3 DoH through the protected QUIC `HttpClient` path,
dedicated gzip/deflate DoH loopback coverage, caller-TLS-config HTTPS
revocation fetch helpers with pinned/root-store loopback tests, and OCSP
request nonce extension encoding; see the T114 section and remaining gaps below.
T108 adds EDNS(0) OPT encode/parse helpers, DoH GET/HTTP-2/Content-Encoding
handling, DoT connection reuse, DoQ multi-address failover, bounded resolver
retry policy, live OCSP/CRL fetch helpers with explicit `ServerConfig` refresh
wiring, and an opt-in `KeychainProvider` client-config helper; see the T108
section and remaining gaps below. T105 adds encrypted DNS resolver transports
(DoH RFC 8484, DoT RFC 7858, DoQ RFC 9250) over the in-crate TLS 1.3/HTTP/1.1
and protected QUIC stacks with loopback tests. It remains an unaudited,
non-production implementation.
T102 adds the opt-in native macOS Keychain FFI bridge and safe PEM bundle
provider adapter (no existing tests require `KeychainFfi`), and fixes a T99
fuzz-reported UTF-8 boundary issue in `x509_dns_matches` for invalid non-ASCII
hostnames.
T100 adds automatic QUIC transport-parameter exchange through the TLS
`quic_transport_parameters` extension (0x0039) with negotiated limit
application, protected connection close/draining and idle-timeout states,
connection-level key-phase update coverage and advisory pacing/recovery edges;
wires resumption tickets and 0-RTT early request data into the `HttpClient`
HTTP/1.1 flow with multi-record early data and rejection resend fallback plus
configurable server rejection skip bounds; and adds HTTP/3 push-to-cache
wiring for cacheable server pushes (with promised `:path`), push policy edge
tests, Alt-Svc cache/wildcard edge tests, and additional RFC 9204 dynamic
QPACK coverage. It remains an unaudited, non-production implementation.

> **Security warning:** Blood's `std.crypto`, `ae.storage.crypto`, and this TLS
> and QUIC stack are early, **unaudited**, and not ready for production. Do not
> treat this implementation as providing production-grade transport security.
> Native OS keychain access is opt-in through `KeychainFfi`; the default login
> keychain path is live-unverified, while only the isolated keychain fixture
> path was exercised on macOS. Product TLS paths verify certificate issuer
> chains against standard distribution PEM bundles by default (T151); the
> low-level `client_config` builder remains structural-only and non-product.
> T172 implements CT SCT parsing/verification, CRLite cascading Bloom filter
> revocation checks, partition-isolated session/KX-hint persistence,
> per-origin certificate exceptions/interstitials, ECH config/policy
> validation plus acceptance checks, and client-certificate import/resolver
> selection, but full ECH HPKE ClientHelloInner encryption, live rustls-style
> session-store ticket injection into the custom handshake, CRLSets/CT log
> distribution fetching, and certificate-transparency log-list management
> remain gaps (see the T172 section below). TLS 1.3 has only the loopback
> OpenSSL 3.6.3 CLI interop probes recorded in T135 below (not a full
> interoperability suite); QUIC/HTTP3/DNS have no external interop evidence.

## Implemented in T275 (resolver config/split-horizon, Happy Eyeballs racer, reactor queue envelope, range revalidation, H2 bulk tests)

T275 closes the remaining feasible `80d9660b` service/resolver/client gaps
after the T194/T203/T215/T228/T260 work, with real implementations and **13 new
tests** (503 total in `blood test crates/ae-net`; Rust `crates/ae-net` at
`80d9660b` has 296 unit/integration tests including the 27 service tests).
No worker threads, `unsafe`, stubs, or Rust-tree edits were added.

- **DNS resolver config + split-horizon fallback (`dns.blood`,
  `service_resolver.blood`):** added `ResolverTransport.System`,
  canonical `ResolverConfig` (`primary`/`primary_endpoint`/
  `split_horizon_fallback`/`fallback_endpoint`/`timeout`/`attempt_delay`,
  `system`, `plaintext`, `with_fallback`, `with_timeout`,
  `with_attempt_delay`), `resolve_full(host, transport, endpoint, timeout)`
  returning the full `DnsResponse` with A/AAAA/HTTPS/SVCB records for system and
  plaintext transports (encrypted transports reuse the existing transport and
  return A/AAAA), and `resolve_with_fallback(host, config)` falling back on
  `NXDOMAIN`/empty answers/transport errors. `NetworkService.resolve_host` now
  uses `resolve_with_fallback`, negative-caches `NXDOMAIN`/`NoAddresses` through
  the coalescer, and preserves real TTL/HTTPS data.
- **Happy Eyeballs v3 racer (`service_resolver.blood`):** added
  `RaceAttempt` and `HappyEyeballsRacer` (`new`, `launch_next`, `timer_due`,
  `is_exhausted`, `next_deadline_ns`, `take_winner`, `remove_failed`) with
  250 ms default pacing, failed-address suppression, and loser collection.
- **Reactor queue envelope + per-request TLS (`service.blood`, `client.blood`):**
  added deterministic `ReactorMsg` (`Start`/`Command`), `ReactorHandle`
  (`new`/`send`/`pending`), `NetworkService.dispatch`/`drain_reactor`, and
  `RequestDescriptor.tls_config: Option<ClientConfig>` applied around each hop
  via `HttpClient.with_replaced_tls_config` and restored on completion
  (`NetworkService.client_tls_config` exposes the default).
- **HTTP/2 multi-chunk response fix (`client.blood`):** `h2_round_trip` now
  accumulates status, headers, and body across reads instead of overwriting
  them with each chunk's partial event outcome; this fixes large H2 downloads
  (upstream's 100 MiB case) and preserves 1xx/trailer handling.
- **Client range/partial/retry parity (`client.blood`):** stale complete
  entries now revalidate without forwarding `Range`/`If-Range` and omit
  `If-Modified-Since` per RFC 9111 §4.3.1; a `304` serves the requested range
  from the freshened entry (206 `from_cache`), and a `200` slices the new
  representation. Added dedicated tests for pooled-idle-EOF idempotent GET
  retry on a fresh connection, cached partial range serving without replaying
  a full GET, and unknown-length partials not cached/replayed.
- **TLS HTTP/2 bulk tests (`tls_loopback_tests.blood`):** added real loopback
  TLS H2 tests for 1 MiB and 100 MiB uploads (window updates) and a 100 MiB
  download, using the in-crate TLS/H2 server/client stacks.
- **Service tests:** +3 deterministic tests for the Happy Eyeballs racer, the
  `ReactorHandle`/`ReactorMsg` queue + dispatch, and per-request TLS override
  application/restoration; resolver tests cover split-horizon fallback directly
  and through `NetworkService.resolve_host`.

### T275 remaining gaps (honest)
- **Still no mio/OS reactor thread:** `ReactorHandle`/`ReactorMsg` are explicit
  deterministic FIFO queues drained by `drain_reactor`/`dispatch`; there are no
  cross-thread channels, `reactor_thread_id`, `ae_base::phase_trace`, or
  mid-socket cancellation within 5 ms. Cancelling an in-flight blocking
  `HttpClient.fetch` cannot interrupt the socket read; credit/pause applies to
  buffered delivery after the response is fetched.
- **Happy Eyeballs racing is a caller-driven state machine:** Blood
  `std.sys.Net` exposes only blocking connect, so `HappyEyeballsRacer` stages
  candidates/timers and callers own the actual socket attempts; the blocking
  `HttpClient.connect` still dials candidates sequentially with its existing
  IPv6/IPv4 address interleaving and does not race them with `attempt_delay`.
- **Resolver worker still caller-pumped:** `ResolverCoalescer` is explicit
  enqueue/complete; `NetworkService.resolve_host` performs the lookup
  synchronously on a miss (no `ae-net-dns` thread or `Waker`). Encrypted
  `resolve_full` paths (DoH/DoT/DoQ) return A/AAAA answers only and do not decode
  HTTPS/SVCB records.
- **H2 transport sharing remains logical:** `H2Pool` models SAN coalescing, 421
  retry, priority waiters, and liveness PING in the service; the blocking
  `HttpClient` pool still keys sockets per authority (no shared SAN socket),
  and live pooled sockets do not emit wire `PING`/`PRIORITY_UPDATE` frames for
  an in-flight synchronous fetch.
- **TLS override scope:** per-request `RequestDescriptor.tls_config` applies to
  the load's HTTP fetch (restored after each hop) but not to the service's
  resolver TLS configuration.
- **Inherited deterministic boundaries:** stale-while-revalidate still drains
  only on `poll_background_refreshes[_up_to]`/`NetworkService.pump`; disk cache
  writes still flush at explicit boundaries; `ClientError` variants and
  service `u64` id/credit types remain Blood shape adaptations documented in
  T194.

### T275 verification
- `blood check` (workspace): clean
- `blood check crates/ae-net`: clean
- `blood test crates/ae-net --timeout 180`: 503 executed, 503 passed, 0
  skipped, 0 refused (Rust comparison: 296 at `80d9660b`)
- `blood lint crates/ae-net --json`: 0 errors, 0 warnings, 18 advice (all
  pre-existing baseline; edited files add no advice/warnings)

## Implemented in T228 (Content-Encoding: br + typed decoding errors)

T228 closes the remaining HTTP Brotli gap in Blood `ae-net` using the existing
clean-room RFC 7932 decoder in `ae-codec` (`decompress_brotli`), with no new
dependencies and no Rust-tree edits.

- **Client decoding:** `DEFAULT_ACCEPT_ENCODING` is now `gzip, deflate, br`
  (matching upstream `80d9660b`), and `decode_content_encoding` handles `br`
  after gzip/deflate with the same reverse-order multi-coding loop. Decoding is
  bounded by `MAX_DECODED_BODY_BYTES` = 256 MiB (aligned with upstream; a bomb
  returns an error instead of exhausting memory). `content-encoding` and
  `content-length` are stripped after successful decoding, and HEAD/empty bodies
  are left undecoded as before.
- **Typed errors:** `ClientError.ContentDecoding(str)` was added (matching
  upstream variant naming/semantics); gzip, deflate, brotli, and unknown coding
  failures now return `ClientError.ContentDecoding` with `"gzip decode: ..."`,
  `"deflate decode: ..."`, `"brotli decode: ..."`, or
  `"unsupported content-encoding ..."` messages instead of generic `Transport`.
  Existing `ClientError` matches in other crates use wildcard arms; workspace
  `blood check` remains clean.
- **DoH raw TLS path:** `resolver_doh_decode_body` now handles `br` with the
  65,535-byte `RESOLVER_MAX_DNS_MESSAGE` output cap and reports
  `"DoH brotli decode failed: ..."` on malformed streams. The H2/H3 DoH paths
  inherit `HttpClient` decoding. Loopback gzip/deflate coverage remains; a
  focused unit test covers valid, malformed, and truncated `br` bodies.
- **Tests:** +2 (489 total): the existing gzip/deflate client loopback test is
  renamed and extended with a Brotli response (redirect-mode assertions kept;
  no count change), plus 1 new typed content-decoding rejection client test and
  1 new DoH body Brotli decode test. Upstream `crates/ae-net` at `80d9660b` has 296
  unit/integration tests; Blood has 489 including pre-existing extra
  loopback/security/cache/service coverage.

### T228 remaining gaps (honest)
- **No streaming Brotli decode:** response bodies are buffered and decoded as
  one block after receipt; the 256 MiB cap is enforced by the decoder on the
  final output, not incrementally staged to consumers.
- **Other typed client variants not ported here:** upstream's
  `ClientError.UnsupportedScheme` and `RedirectBlocked` remain represented by
  Blood's existing `InvalidUrl`/`Transport` behavior (pre-existing tests pin
  that), and `RedirectMode.Error` still returns `Transport`.
- **No encoder:** `ae-codec` exposes only bounded Brotli decompression; no
  Brotli compressor is implemented in Blood.

### T228 verification
- `blood check`: clean
- `blood check crates/ae-text`/`ae-net`: clean
- `blood test crates/ae-text crates/ae-codec crates/ae-net` (uncached,
  `BLOOD_NO_VERDICT_CACHE=1`): 848 executed, 848 passed, 0 skipped (251 + 108 +
  489; serial `BLOOD_JOBS=1` after two pre-existing loopback flakes in
  proxy/service tests passed on isolated retry)
- `blood lint crates/ae-text`/`ae-net`/`ae-codec`: 0 warnings, 0 errors; only
  pre-existing baseline advice remains (new T228 lines add no advice)
- `blood check` workspace: clean

## Implemented in T215 (stale-if-error, bounded SWR drain/telemetry, disk digests, partial persistence)

T215 closes the remaining T203 cache/service polish gaps in Blood `ae-net` with
real implementations and **8 new tests** (487 total; Rust `crates/ae-net` at
`80d9660b` has 296). No worker threads or unsafe code are used; the Rust tree is
untouched.

- **RFC 5861 §4 `stale-if-error`:** `CacheEntry.allows_stale_if_error` mirrors
  upstream `check_stale_if_error` (response `no-cache`/`must-revalidate`/
  `proxy-revalidate`/`s-maxage` and request `no-cache`/`max-age=0` forbid
  recovery; request `stale-if-error` extends the larger window; stale only when
  `age >= freshness_lifetime` and staleness within the window). `HttpClient`
  now falls back to the stale revalidation entry on `500`/`502`/`503`/`504`
  responses and on network round-trip errors, serving the cached body/ranges
  with an updated RFC 9111 `Age` header and `from_cache = true`, and skips
  storing the failing 5xx response. Tests cover directive/window decisions,
  500 fallback, and connection-failure fallback.
- **Bounded SWR queue + telemetry + pump draining:** `HttpClient` refresh queue
  is bounded (default 64, `with_background_refresh_limit`); duplicate in-flight
  URIs still coalesce, full-queue enqueues increment `dropped` and still serve
  stale. `BackgroundRefreshStats` (`background_refresh_stats`) exposes queued,
  max_pending, scheduled, attempted, applied, failed, dropped, and last_error.
  Refresh failures (network, redirect, uncacheable/zero-freshness response,
  unmatched 304) now return typed strings and increment `failed`/`last_error`
  instead of silently dropping; `poll_background_refreshes_up_to(limit)` drains
  a bounded slice and retains remaining queue order. `NetworkService.pump` now
  automatically drains up to `refresh_budget` (default 8,
  `with_refresh_budget`) queued refreshes each iteration, with
  `drain_background_refreshes` and `background_refresh_stats` hooks. Tests cover
  bounded drops/partial drain/failure counters and service pump auto-drain
  success/failure telemetry.
- **Per-entry disk index digests:** `DiskIndexRecord` persists a 64-char
  SHA-256 `content_digest` of the encoded entry file bytes. `DiskCache.get_entry`
  verifies the digest before decoding, and `DiskCache.open` validates every
  indexed entry file digest on startup, deleting mismatched entries and
  rewriting the index. Older indexes lacking the digest fail decode and rebuild
  from `entries/*.entry` with freshly computed digests. Tests verify the index
  digest matches the entry bytes and a tampered entry with an intact index is
  rejected and removed.
- **Incomplete partial persistence/promotion:** partial sets are stored in
  `entries/<partial-hash>.entry` under a domain-separated hash namespace with a
  frozen partial payload suffix (complete length, strong validator, sorted
  segments), while complete entry files keep their existing encoding. Pending
  partial puts/removes are flushed with the cache (`store`, `store_partial`,
  eviction, purge, invalidation), `preload_all_disk_entries` and
  `preload_disk_for` restore partial sets into memory (including zero-memory
  disk-only promotion), and completing a representation removes the partial
  disk record and writes the complete entry. Tests cover incomplete partial
  restart reload, zero-memory `preload_disk_for`, and completion across restart.

### T215 remaining gaps (honest)
- **No autonomous background thread:** SWR refreshes remain deterministic;
  client callers must poll (`poll_background_refreshes[_up_to]`) and service
  work advances only on `NetworkService.pump`. Failed refreshes are counted with
  `last_error` but are not automatically retried/backed off; the stale entry
  remains for the next qualifying fetch.
- **Service refresh cookie/HSTS parity:** `NetworkService.pump` auto-drain runs
  the client refresh worker against the client cookie/HSTS state; refreshed
  cookies from those background responses are not copied back into the
  per-partition `PartitionState` until the next load/partition sync.
- **Stale-if-error range edge:** stale-if-error fallback uses the revalidation
  entry captured for non-range requests; stale complete entries requested with
  `Range` continue through the existing byte-range/partial path (no
  stale-if-error fallback there). No retry of a 5xx after fallback.
- **Partial disk lookup capability boundary:** `partial_lookup` remains
  memory-only; disk partial sets are promoted by `HttpCache.with_disk` preload
  or `preload_disk_for` (service fetch path), not by `lookup_with_disk`
  (complete entries only). Direct zero-memory `HttpCache.with_disk` users must
  call `preload_disk_for` before `partial_lookup`. Snapshot
  `save_to_path`/`load_from_path` APIs remain separate from the per-entry disk
  layout, and startup digest verification reads every indexed entry file.
- **Unchanged service gaps from T194/T203:** no live mid-socket cancellation,
  no socket-level PING framing/streaming or shared SAN socket coalescing, no
  background resolver racing, and no Per-Request `tls_config` override remain.

### T215 verification
- `blood check crates/ae-net`: clean
- `blood test crates/ae-net` (uncached): 487 executed, 487 passed, 0 skipped
- `blood lint crates/ae-net`: 0 warnings, 0 errors, 15 advice (baseline)
- `blood check` workspace: clean

## Implemented in T203 (two-tier disk cache, memory LRU, stale-while-revalidate, cookie persistence, No-Vary-Search, multipart 206)

T203 closes the remaining T185/T194 cache/privacy gaps in Blood `ae-net` with real
implementations and **16 new tests** (479 total; Rust `crates/ae-net` at
`80d9660b` has 285 unit tests in `src` plus 11 integration tests = 296). The Rust
tree is untouched.

- **Per-entry disk cache (`cache_disk.blood`):** new `DiskCache` / `DiskCacheKey` /
  `DiskEntryData` / `DiskIndexRecord` implement the upstream layout under a cache
  directory: `entries/<sha256-hex>.entry` atomic checksummed entry files (magic
  `AEDC`, version 1, bounded SHA-256 frame), `index.bin` checksummed metadata index
  (magic `AEDI`), hash names derived only from canonical partition/method/URI/vary
  bytes, 512 MiB default disk budget constant, LRU disk eviction by monotonic
  sequence, oversize rejection without evicting existing entries, corrupt/missing
  entry deletion, unexpected-stem rejection, and full `entries/*.entry` index
  rebuild when `index.bin` is missing or fails checksum/format verification. All
  writes use `tls12_write_atomic_private` (exclusive temp + durable rename).
- **Two-tier `HttpCache` (`cache.blood`):** `HttpCache.with_max_bytes` enforces a
  memory byte budget with LRU eviction across complete entries and partial sets
  (`estimate_entry_bytes`, `current_bytes`, oversized entries dropped without
  eviction); `HttpCache.with_disk` opens/preloads checksummed disk entries (also
  restoring code-cache side entries), `HttpCache.lookup_with_disk` searches disk
  index records with `No-Vary-Search` on memory miss, `HttpCache.flush_disk`
  applies queued disk puts/removes atomically, `HttpCache.preload_disk_for`
  promotes matching disk entries for the service fetch path, and
  `HttpCache.freshen_validated` revalidates both in-memory and disk-only entries
  (304 header merge, freshness recompute, disk rewrite; no stack overflow when
  `max_memory_bytes == 0`). `lookup` remains the read-only compatibility view for
  external callers (ae-kernel); `lookup_touch` records LRU recency and is used by
  the client and service paths.
- **Stale-while-revalidate (RFC 5861 §3):** `CacheDecision.StaleWhileRevalidate`
  is returned for stale entries inside `stale-while-revalidate`, unless
  `must-revalidate`/`proxy-revalidate`/`s-maxage` or request tightening
  (`max-age`/`min-fresh`/`max-stale`/`no-cache`) applies. `HttpClient` serves the
  stale entry immediately and queues a deterministic deduplicated refresh
  (`background_revalidate`, `pending_background_refreshes`,
  `poll_background_refreshes`, `wait_for_background_refreshes`,
  `with_background_revalidate`); processing performs the conditional request with
  stored `If-None-Match`/`If-Modified-Since` (stripping `Range`), applies 304
  header merge or a fresh 200 store, persists response cookies, and supports the
  synchronous fallback (`background_revalidate = false`). No worker thread is
  used; refresh execution happens when the caller polls/waits.
- **Cookie persistence (`cookies.blood`):** `CookieStore.encode`/`decode` use a
  checksummed atomic format (magic `AECK`, version 1, SHA-256) preserving policy,
  name/value/domain, host-only, path, Secure/HttpOnly/SameSite, expiry/session,
  CHIPS partition key, and creation time; expired cookies are pruned and corrupt/
  truncated/over-limit data is rejected. `CookieStore.save_to_path`/
  `load_from_path` are atomic/private (missing = empty, corrupt = error);
  `HttpClient.save_cookies`/`load_cookies` expose the hooks; `NetworkService`
  with disk persistence loads/persists per-partition cookies under
  `<dir>/cookies/<partition>.bin`.
- **Service disk hooks:** `NetworkService.with_disk_cache` now opens
  `<dir>/cache` via `HttpCache.with_disk`, keeps per-partition HSTS/cookie files,
  preloads matching disk entries before fetching, flushes pending disk cache
  operations after fetches and in `persist`, and loads persisted cookies on
  partition creation.
- **No-Vary-Search:** applied to disk index candidates
  (`no_vary_search_header` in index/entry, exact + base-URI matching) and to
  `HttpCache.partial_lookup` (scans partial keys for equivalent URIs). Existing
  memory lookup continues to match `No-Vary-Search` entries.
- **Multipart 206 decomposition:** `HttpClient` parses `multipart/byteranges` /
  `x-byteranges` 206 responses, validates common complete length/range/body sizes
  per RFC 9110 §15.3.7.2, and stores each part as a partial cache entry via
  `store_partial`, allowing adjacent parts to combine into a complete cached
  response (tested loopback: two parts combine to `HelloWorld` with no second
  origin request).
- **Ported test equivalents:** memory LRU/oversize, No-Vary-Search disk reload
  and disk-only lookup, corrupt entry deletion + index rebuild, disk LRU/hash
  naming/budget, code-cache persistence across 304/replacement/Clear-Site-Data,
  disk-only 304 freshening, stale-while-revalidate windows/decision, partial
  No-Vary-Search, SWR stale-serve/refresh/304 merge/coalesce/sync fallback,
  multipart 206 combine, cookie persistence roundtrip/prune/corrupt, and service
  cookie/disk-only-304 restart coverage.

### T203 remaining gaps (honest; T215 closed stale-if-error, bounded SWR drain/telemetry, disk digests, and partial disk persistence — see T215 above)
- **No background thread/reactor for SWR:** Blood's synchronous capability model
  keeps refreshes in a deterministic queue processed by
  `poll_background_refreshes`/`wait_for_background_refreshes`; a stale hit alone
  does not autonomously dial the origin until the caller polls/waits (and
  `NetworkService.pump` does not auto-drain the refresh queue). Refresh failures
  simply drop the queued refresh without retry telemetry.
- **Explicit disk flush boundary:** `HttpCache.store`/`freshen_validated_memory`
  cannot call `std.sys.Fs` without adding the `Fs` capability to `HttpClient.fetch`
  (which would break external callers), so they queue disk writes/removes that
  `HttpCache.flush_disk` or the `NetworkService` disk hooks apply; direct
  `HttpCache.with_disk` users must call `flush_disk` before dropping the cache.
  `NetworkService` preflights disk entries into memory before fetch.
- **Partials/code-cache disk edge cases:** only complete HTTP entries (plus
  attached code-cache side entries) are persisted per-entry on disk; incomplete
  206 partial sets remain memory-only until promoted, matching upstream, and a
  multipart 206 that does not complete the representation is not persisted across
  restart. Disk-only `store_code_cache` requires the owning entry to be in memory
  or preloaded.
- **Stale-if-error decision:** the `stale-if-error` directive is parsed in tests
  but not yet wired as a cache-decision/fallback path (only RFC 5861 §3
  `stale-while-revalidate` is implemented).
- **No per-entry disk file checksum metadata in the index:** index records carry
  sizes/LRU/budgets but each entry file is independently SHA-256 framed and
  verified on read/rebuild; a valid index pointing at a missing file drops that
  entry on startup.

### T203 verification
- `blood check crates/ae-net`: clean
- `blood test crates/ae-net` (uncached): 479 executed, 479 passed, 0 skipped
  (463 pre-existing + 16 new T203 tests)
- `blood lint crates/ae-net`: 0 warnings, 0 errors, 15 advice (pre-existing baseline)
- `blood check` workspace: clean

## Implemented in T194 (polled `NetworkService`/pool/resolver/cookie/disk core)

T194 ports the feasible upstream `crates/ae-net/src/service/**` behavior from
`80d9660b` into Blood `ae-net` with real implementations and **27 new tests**
(463 total). The Rust tree is untouched. Because Blood is synchronous with no
`mio`, `NetworkService` is a deterministic queue/pump service over the existing
`HttpClient`, resolver, `HttpCache`, and partitioned cookie/HSTS stores rather
than a background reactor thread:

- **Service core (`service.blood`):** `NetworkService` (`new`,
  `with_tls_config`, `with_platform_tls`, `with_limits`, `with_resolver_config`,
  `with_configs`, `with_disk_cache`), `LoadId`, `RequestPriority` (RFC 9218
  clamping), `RequestDescriptor`/`get`, `ServiceResponseHead` (renamed for the
  Blood flat namespace conflict with `http1.ResponseHead`), `LoadError`
  (`Cancelled`/`Client(ClientError)`), `LoadEvent`
  (`Redirect`/`Head`/`Data`/`End`/`Failed`), `LoadCommand`
  (`Cancel`/`SetPriority`/`Credit`/`Pause`), `start`/`send`/`pump`/
  `next_event`/`drain_events`, `cancel`/`credit`/`pause`/`set_priority`,
  `active_loads`/`poll_iterations`, `pool_stats`, `resolver_stats`,
  `select_cookies`/`store_cookie`, `clear_partition`, `resolve_host`, and
  `persist`. `pump` dispatches queued loads in RFC 9218 urgency/FIFO order,
  follows redirects while emitting `Redirect` events (stripping
  authorization/cookie cross-origin, rewriting method/body on 303/301/302 POST,
  stripping conditional validators per hop, honoring `RedirectMode` (`Error`/`Manual`) and `max_redirects`), enforces total deadlines
  across hops, attaches the `Priority` header when non-default, handles
  `Clear-Site-Data` via the client, and delivers body bytes in `Data` chunks
  strictly within caller credit (`Pause` stops delivery, `Credit > 0`
  unpauses, `Cancel` emits `Failed(Cancelled)` and drops buffered data).
  Service partitions keep per-`StoragePartitionId` cookie/HSTS state and swap
  it around client fetches so cookies/HSTS never cross storage partitions.
- **Shared cookie loader (`service.blood`):** `CookieSelection`,
  `is_same_site_for_cookies` (RFC 6265bis §5.2 client origin/top-level/frame/
  ancestor chain), `select_cookie_header`, and `store_response_cookies` are the
  single implementation; `HttpClient.attach_cookies` and
  `process_response_cookies` now delegate to them (no duplicate parsing).
- **HTTP/2 pool (`service_pool.blood`):** `PoolLimits`/`PoolStats`, `PoolKey`
  (partition/scheme/port/credentials/proxy isolation), `PriorityQueue`
  (urgency then FIFO), `PooledH2Connection`, `H2Pool` with
  `register_h2_connection` (per-host/total limits, LRU idle eviction),
  `find_established_match`/`find_pending_match`, SHA/CN-fallback-free SAN
  matching (`cert_matches_host` parse of X.509 SAN dNSName/iPAddress via
  `x509_parse_certificate`, `dns_name_matches` RFC 6125 single-label
  wildcards), `can_coalesce_host`/`disallow_host`, stream open/close/reuse/
  coalesce stats, `enqueue_waiter`/`take_best_waiter`, `mark_goaway`,
  `record_retry` (`RetryKind` GoAway/RefusedStream/Misdirected/StaleReuse),
  `should_retry_misdirected`, `is_idempotent_method`, PING liveness
  (`service_liveness` sends/acks probes, times out unresponsive connections,
  evicts idle lifetime, `next_liveness_deadline_ns`), `snapshot_stats`, and
  `clear_partition`. The service wires H2Pool to real `HttpClient` H2
  responses: exact-authority reuse increments `streams_reused`, cross-host SAN
  matches mark `streams_coalesced`, `421` on a coalesced load disallows the
  host and retries uncoalesced (`streams_retried_misdirected`), H2 connections
  capture the peer leaf DER through the new `HttpClient.last_peer_certificate`
  (`ClientTlsStream.peer_cert_der`), and `pump` runs liveness maintenance.
  Live loopback H2 tests verify single-connection pooling/reuse and a 421
  retry; `H2Pool` unit tests verify SAN coalescing/isolation, priority queue,
  liveness timeout, eviction, and retry counters.
- **Resolver coalescing (`service_resolver.blood`):** `ResolverConfig`
  (endpoint/transport/timeout/attempt_delay), `ResolverStats`,
  `InitialTransport`/`select_initial_transport` (HTTPS `h3` before TCP
  fallback), `ResolveDispatch` (`Ready`/`CachedNegative`/`Pending`),
  `ResolverCoalescer` with partition-isolated TTL `DnsCache`, IP-literal and
  `localhost` fast paths, in-flight singleflight waiter coalescing,
  `complete_lookup`/`fail_lookup` fan-out, positive/negative caching, and
  cache/coalescing stats. `NetworkService.resolve_host` uses the coalescer and
  runs configured transports (`resolve_with_config_options`) or the system
  resolver (`std.sys.Dns.resolve`) synchronously on miss.
- **Disk cache hooks:** `NetworkService.with_disk_cache` loads the T185
  checksummed `HttpCache` snapshot (`<dir>/cache.bin`), creates/loads
  per-partition HSTS files (`<dir>/hsts/<StoragePartitionId>.bin`), and
  auto-saves cache/HSTS after each completed response plus explicit `persist`.
  `max_disk_bytes` is enforced on encoded cache snapshot size. This pairs with
  T185 `HttpClient.save_cache/load_cache/save_hsts/load_hsts` persistence.
- **Client/T185 304 revalidation closed as part of warm reload:** `HttpClient`
  now stores staler responses when they carry a validator (`ETag`/`Last-Modified`)
  even with zero freshness lifetime, attaches `If-None-Match`/
  `If-Modified-Since` from a `Revalidate` cache decision, merges 304 headers
  with the cached entry and serves the cached body with `from_cache = true`,
  strips conditional validators across redirect hops, and exposes
  `client_tls_config`/`clear_partition` (`CookieStore.clear_all` added for
  per-storage-partition clearing). Warm-reload, redirect-validator, clear-site-
  data, fragment-cache/invalidation, credit/pause/cancel, priority, cookie
  isolation, and H2 loopback tests cover these paths.

### T194 remaining gaps (honest)
- **No mio reactor thread / async socket state machine:** there is no
  `ReactorHandle`/`ReactorMsg`, cross-thread channels, `reactor_thread_id`, or
  `ae_base::phase_trace` integration. `NetworkService.pump` is explicit and
  synchronous; idle work is zero only because callers do not pump. Cancelling a
  load that has already entered a blocking `HttpClient.fetch` cannot interrupt
  the in-progress socket read within 5 ms, and body credit/pause applies to
  buffered delivery after the response is fetched rather than withholding
  socket reads or H2 `WINDOW_UPDATE` frames (the client's sync H2 loop releases
  flow-control credit as it reads). `credit_backpressure_and_pause_control_delivery`
  and `cancel_*` are adapted to deterministic delivery/queued-cancel semantics.
- **Transport-level SAN coalescing not shared on one socket:** `H2Pool` models
  RFC 9113 §9.1.1 coalescing and the service uses it for logical metrics/421
  retry, but the blocking `HttpClient` connection pool keys connections per
  authority host, so requests to a coalesced SAN host still open their own TLS
  socket (though the retry/stat behavior works and same-authority H2 reuse is
  real). Actual socket-level liveness `PING` frames are likewise not sent on
  live pooled transport sockets; `H2Pool.service_liveness` is a deterministic
  model called by `pump` and tested directly.
- **Resolver worker/racing gaps:** `ResolverCoalescer` is caller-pumped rather
  than backed by an `ae-net-dns` worker thread and `mio::Waker`; `attempt_delay`
  is stored but there is no `HappyEyeballsRacer` TCP racing in the service
  (the client has synchronous IPv6/IPv4 interleaving). `ResolverConfig` is
  endpoint-based and lacks upstream split-horizon fallback wiring;
  `resolve_host` on the system resolver synthesizes a 60 s TTL and cannot
  distinguish NXDOMAIN from empty answers. Per-request `tls_config` override
  and proxy configuration on `NetworkService` constructors are not exposed.
  `resolve_host` effects are `{Random, Net, Clock, Dns}`.
- **Service API shape differences:** Blood flat namespace required
  `ServiceResponseHead` (upstream `ResponseHead` collides with `http1`).
  `LoadId`/credits/limits use `u64` instead of `usize`. `LoadError` implements
  `std.Show` (no Rust `std::error::Error` analogue); pool/disk failures map to
  `ClientError.Transport` strings. There is no per-load `phase_trace` or
  `RequestTrace`, and `RequestDescriptor` has no `tls_config` field.
- **Priority active-stream updates:** queued loads are dispatched in urgency
  order and the initial `Priority` header is sent, but `SetPriority` on an
  already-sent H2 stream cannot emit a live `PRIORITY_UPDATE` frame (the
  request completes synchronously); `H2Connection.send_priority_update` and
  `H2Pool` waiter ordering provide the tested frame/queue primitives.
- **Disk cache limits (closed by T203):** the T194-era limits — one atomic
  T185 snapshot instead of two-tier hash-named entry files, unenforced
  `max_memory_bytes`, no disk-only 304 promotion, no cookie disk persistence,
  and no background stale-while-revalidate — are implemented in T203 above;
  the legacy `save_cache`/`load_cache` snapshot APIs remain for explicit
  single-file snapshots. See T203 remaining gaps for the residual synchronous
  flush/flush boundary and SWR polling caveats.
- **Service tests count comparison:** upstream `crates/ae-net` at `80d9660b` has
  285 `#[test]` in `src` (27 in `service/**`: 19 integration-style service
  tests + 4 pool + 4 resolver) plus 11 integration tests in `tests/` (296
  total). Blood now runs **463** tests (436 pre-existing + 27 new service/
  pool/resolver/cookie/disk/H2 tests), with adapted deterministic semantics for
  reactor-timing tests noted above.

### T194 verification
- `blood check crates/ae-net`: clean
- `blood test crates/ae-net` (uncached): 463 executed, 463 passed, 0 skipped
  (436 pre-existing + 27 new T194 tests)
- `blood lint crates/ae-net`: 0 warnings, 0 errors, 15 advice (13 pre-existing
  baseline + 2 new: `store_response_cookies` bool parameters and `PoolStats`
  `Copy` size advice)
- `blood check` workspace: clean

## Implemented in T85 (in addition to T81/T76/earlier work)

### TLS / X.509
- Live cross-connection resumption over TCP: `ServerConnection` now owns a
  `TlsTicketStore`, accepts a shared store via `with_ticket_store`, exposes
  `ticket_store`/`take_ticket_store`. `ServerConfig.with_time` supplies ticket
  timestamp authority. Post-handshake NewSessionTicket messages are sealed
  under application traffic keys after the handshake. `ClientConnection`
  exposes `receive_session_tickets`, `take_session_tickets`,
  `take_ticket_store`, `psk_selected`, `early_data_offered`,
  `early_data_accepted`, and `early_traffic_secret`; a loopback test drives two
  real TCP handshakes where the second resumes via PSK with early data accepted.
- OCSP responder signature verification: parsed responses retain raw
  `tbsResponseData`, signature algorithm/parameters/signature, and optional
  embedded responder certificates. `x509_verify_ocsp_response_signature` and
  `x509_verify_ocsp_response` verify RSA-PKCS1/RSA-PSS/ECDSA/Ed25519 (using
  embedded certs authorized by the issuer when present);
  `x509_ocsp_cert_status` now fails closed on invalid responder signatures.
- IDNA/punycode host handling: `server_name` normalizes via
  `ae.url.domain_to_ascii` (UTS #46) and certificate DNS matching normalizes
  Unicode hosts/patterns with punycode.
- Exact calendar-day validity bounds: `x509_validate_civil_time`,
  `x509_is_leap_year`, and `x509_days_in_month` reject impossible dates such
  as Feb 29 in non-leap years, Feb 30, Apr 31, hour 24, and second 60.
- RSA-PSS parameter inference and SPKI OID: omitted hash/MGF1/salt values are
  inferred (hash defaults to MGF1 hash or SHA-256, MGF1 matches hash, salt
  defaults to hash output length; explicit salt accepted). `id-RSASSA-PSS`
  SPKI keys are parsed into RSA public keys, `tls_hs_spki_is_rsa_pss` is
  exposed, default signature algorithms include `rsa_pss_pss_*`, and
  CertificateVerify plus X.509 signature verification accept PSS SPKI keys.
- Random-free client certificate signing now covers **RSA-PSS** via a seeded
  deterministic EMSA-PSS signer (`tls13_sign_rsa_pss_seeded`,
  `tls13_sign_certificate_verify_seeded`) using the configured client entropy
  seed, alongside Ed25519. Added generated RSA client-certificate fixtures and
  a full client-auth handshake test. ECDSA client signing remains on the
  Random-requiring path.
- Zeroization helpers: `tls_zeroize_bytes`, `tls_zeroize_byte_vecs`,
  `TlsSessionTicket.zeroize`, `TlsTicketStore.zeroize` (explicit, because
  Blood has no destructors).

### QUIC
- 0-RTT packets: `QuicConnection` derives 0-RTT keys from TLS early traffic
  secrets (client uses offered ticket suite before ServerHello), emits
  long-header 0-RTT packets for pending application stream data, and servers
  process 0-RTT packets only when early data is accepted. Added
  `server_with_tickets`, early-data/PSK/ticket getters, and a loopback test
  sending `0rtt-data` before the handshake completes.
- ECN: outgoing codepoint configuration (`with_ecn_codepoint`) and
  `quic_connection_take_transmits_ecn` return per-datagram ECN codepoints;
  incoming ECN marks (`handle_datagram_*_ecn`) accumulate per-space ECT(0)/
  ECT(1)/CE counts, ACK_ECN frames are emitted, and CE events drive congestion
  response.
- Path migration and per-path anti-amplification: `observe_peer_address`
  starts validation with a PATH_CHALLENGE and resets per-path byte counters;
  `QuicServerEndpoint.handle_datagram` challenges packets from a changed
  source address and switches the validated remote after PATH_RESPONSE.
  Per-path 3x amplification limit is enforced alongside connection-wide
  accounting.
- Stream priority scheduling (`stream_set_priority`, `stream_priority`) orders
  pending STREAM frames by priority; proactive `MAX_STREAMS` granting
  (`with_stream_grant_window`, `grant_streams`) advances local limits and
  queues updates; multi-CID active-limit rotation (`rotate_issue`,
  `set_active_cid_limit`, `local_connection_ids`) retires older local CIDs and
  peers emit RETIRE_CONNECTION_ID.
- Retransmission remains the compact stored-payload frame requeue mechanism
  (non-ACK frames retained per sent packet); no external QUIC interop tests.

### HTTP/3
- Control-stream tracker (`H3ControlTracker`) parses SETTINGS/GOAWAY/
  MAX_PUSH_ID updates; `h3_send_goaway` and `h3_send_max_push_id` queue frames.
- Request cancellation via `h3_client_cancel_request`/`h3_server_cancel_request`
  (RESET_STREAM); `h3_server_receive_requests` skips reset streams.
- Server push basics: `h3_server_send_push` writes PUSH_PROMISE and a
  server-initiated unidirectional push stream with response HEADERS/DATA;
  `h3_client_read_response` records push IDs and `h3_client_receive_push`
  decodes a push stream.
- Dynamic QPACK integration: `H3DynamicEndpoint` sessions
  (`h3_client_start_dynamic_session`, `h3_server_start_dynamic_session`,
  `h3_learn_peer_streams`) encode/decode dynamic table fields over HTTP/3
  encoder/decoder streams, with dynamic client request/server response
  helpers and a protected QUIC loopback test.

## Implemented in T89

### HTTP/3
- `HttpClient.with_http3(true)` routes HTTPS fetches through protected QUIC
  over real UDP sockets (`h3_client.blood`), reusing persistent per-origin
  sessions. A loopback test drives headers, POST body, multiple requests on
  one connection, server GOAWAY drain, automatic reconnect and a second
  connection. `NegotiatedProtocol.Http3` plus
  `HttpClient.h3_connections_opened`/`h3_goaway_events` are exposed.
- Explicit stream state table (`H3StreamTable`) enforces client/server stream
  ID parity, half-close transitions, reset state, GOAWAY decrease-only IDs,
  MAX_PUSH_ID increase-only limits and push cancellation. `H3ControlTracker`
  parses CANCEL_PUSH; `h3_client_cancel_push`/`h3_send_cancel_push` emit it and
  `h3_server_cancel_push` resets/stops push streams; cancelled/reset push
  streams are skipped by `h3_client_receive_push`.
- Dynamic QPACK backpressure: `H3DynamicEndpoint` advertises
  `SETTINGS_QPACK_BLOCKED_STREAMS` via `h3_settings_with_qpack_options`,
  enforces encoder/decoder blocked-stream budgets, parks blocked sections with
  `decode_fields_with_backpressure`/`retry_blocked_sections`/
  `take_blocked_result`, rejects capacity increases above the negotiated
  maximum, emits Set Dynamic Table Capacity instructions, defers oversized
  inserts (`capacity_skipped_inserts`), and falls back to QPACK literal field
  lines under capacity pressure.
- The legacy static H3 helpers (`h3_protected.blood`) are retained as
  compatible building blocks used by the integrated client and server flow;
  the legacy in-memory path is not removed.

### QUIC
- Full frame-metadata retransmission ledger (`QuicLossRecovery`):
  `QuicSentPacket` tracks decoded `frames` and `zero_rtt`, `on_packet_sent_frames`
  records flushed CRYPTO/STREAM/control frames, ACK/loss/timeout requeue lost
  frames as metadata (legacy opaque payload fallback preserved),
  `ledger_packet_count`/`ledger_packet`/`ledger_frames`/`ledger_frame_count`
  expose the ledger, and `QuicConnection.loss_ledger_*` query it.
- 0-RTT rejection fallback: when the server rejects early data after 0-RTT
  packets were sent, client recovery removes those packets and requeues their
  frames as 1-RTT pending frames; loopback test confirms STREAM data arrives
  after rejection (`zero_rtt_rejected`, `zero_rtt_fallbacks`).

### TLS / X.509
- Deterministic seeded ECDSA P-256/P-384 signing (`tls_ecdsa_det.blood`,
  `tls13_sign_ecdsa_seeded`) using RFC 6979-style HMAC-DRBG nonce derivation
  mixed with the client entropy seed, low-S normalization, and no
  `std.sys.Random`. Wired into `tls13_sign_certificate_verify_seeded`; full
  ECDSA P-256 client-certificate handshake plus P-256/P-384 direct verify
  tests added with generated clientAuth fixtures.
- `ServerConfig.with_client_auth_revocation_material` attaches CRL/OCSP
  `X509RevocationMaterial` and `with_client_auth_revoked_serials` attaches
  explicit revoked issuer/serial pairs; both are checked during client
  certificate authentication. Tests cover valid baseline, revoked CRL, empty
  CRL, revoked/good OCSP and revoked serial rejection.

## Implemented in T92

### HTTP/3 / Alt-Svc
- RFC 7838 Alt-Svc parser/cache (`alt_svc.blood`): parses protocol lists with
  `ma`/`persist`, alternate host/port authorities, expiry, `clear`, and
  per-origin lookup. `HttpClient` registers `Alt-Svc` headers from HTTPS
  responses and automatically upgrades matching origins to HTTP/3; a failed
  upgrade removes the cache entry, increments `h3_fallbacks`, and falls back to
  TCP HTTP/1.1/HTTP/2. `with_http3(true)` remains an explicit force mode and
  `without_alt_svc()` disables discovery; `with_http3_qpack()` and
  `with_http3_push_limit()` configure local QPACK and MAX_PUSH_ID settings.
- Dynamic QPACK is wired into `H3ClientConnection`/`HttpClient`: the handshake
  opens a dynamic session (`SETTINGS_QPACK_MAX_TABLE_CAPACITY` 4096 and
  blocked-stream budget 16 by default, configurable), starts the encoder at
  capacity zero until peer SETTINGS, applies peer
  `SETTINGS_QPACK_MAX_TABLE_CAPACITY` with a Set Dynamic Table Capacity
  instruction, drains peer encoder/decoder streams, encodes request fields
  dynamically with literal fallback when the blocked-stream budget is exceeded,
  and parks/retries blocked response field sections until encoder instructions
  arrive. `HttpClient.h3_last_qpack_*()` expose negotiated capacity/insertion
  metrics. Loopback tests cover dynamic request/response round trips and a
  server that deliberately delivers a dynamic response HEADERS block before its
  encoder-stream insert.
- Server push consumption API: `H3ClientConnection` records PUSH_PROMISE IDs
  and server push streams (with dynamic QPACK decoding), sends MAX_PUSH_ID on
  the control stream, and `HttpClient.take_h3_pushes()` /
  `HttpClient.poll_h3_pushes()` return `H3ClientPush` records
  (`push_id`, `stream_id`, `status`, decoded headers, body). Reset/cancelled
  push streams are skipped and counted.
- Legacy static H3 helpers in `h3_protected.blood` are retained and documented
  as compatible low-level/static-mode building blocks for static-only test
  servers and direct codec tests; the integrated `HttpClient` path uses the
  dynamic QPACK path above.

### TLS / X.509
- Deterministic seeded ECDSA now covers P-521 as well as P-256/P-384:
  `tls13_sign_ecdsa_seeded` takes `curve_kind` 2 for P-521, uses SHA-512 /
  HMAC-SHA-512 RFC 6979 nonce derivation, fixed-width 66-byte `r || s`, low-S
  normalization, and `tls13_sign_certificate_verify_seeded` dispatches the
  `ecdsa_secp521r1_sha512` scheme without `std.sys.Random`. Tests verify seeded
  P-521 signatures, determinism, seed sensitivity, and scheme dispatch.
- RSA-PSS `id-RSASSA-PSS` SPKI parameter restrictions: new
  `x509_spki_rsa_pss_parameter_restrictions` extracts optional key parameters;
  `tls13_verify_certificate_verify` and `x509_verify_signature_raw` reject
  PSS signatures whose hash/salt do not match the key's restrictions. Tests
  construct a restricted SHA-384/salt-48 SPKI and check matching acceptance and
  SHA-256 rejection.
- TCP 0-RTT early application data: `ClientConnection.complete_io_with_early_data`
  emits one encrypted early-application-data record under the ticket's early
  traffic secret before reading ServerHello (bounded by caller max bytes) and
  exposes `early_data_sent`/`early_data_sent_bytes`. `ServerConnection`
  decrypts accepted early records during the handshake into
  `early_data_received`/`early_data_received_bytes` (enforcing the accepted
  limit) and, when early data was offered but rejected, skips bounded early
  records (16 records / 64 KiB) while completing the PSK handshake. Loopback
  TCP tests cover accepted 0-RTT delivery and rejected 0-RTT with client
  resend over the established connection.
- Revocation refresh helpers: `X509RevocationMaterial.refresh_from_pem`
  (atomic CRL/OCSP PEM replacement), `clear`, `add_crl_der`, `add_ocsp_der`,
  and `ServerConfig.refresh_client_auth_revocation_material` /
  `clear_client_auth_revocation_material` /
  `refresh_client_auth_revoked_serials` / `clear_client_auth_revoked_serials`.
  Tests exercise refresh from revoked to non-revoking material and atomic
  failure on malformed PEM.

### QUIC
- RFC 9002 ledger priority/epoch weighting: `quic_frame_retransmit_priority`
  classifies CRYPTO (0), STREAM (1), other retransmittable control (2), and
  non-retransmittable frames (3); `ledger_frames_by_priority`,
  `ledger_priority_counts`, and `quic_order_frames_by_priority` order lost-frame
  retransmission (and connection requeue paths) by priority while preserving
  packet/frame order within a class; `QuicConnection.loss_ledger_*` expose the
  ordering and counts.
- Loss/PTO refinements: `QuicLossRecovery.on_ack` now applies the RFC 9002
  packet threshold (k=3) in addition to the time threshold;
  `pto_duration_ns(space)` computes smoothed RTT + max(4*rttvar, 1ms) + 25ms
  application-space max_ack_delay with `2^pto_count` exponential backoff;
  `pto_deadline_for_space` and `detect_lost_on_pto` provide per-space PTO
  handling, and `QuicConnection.pto_deadline_for_space` exposes it.
- Transport parameter helpers (`quic_params.blood`): typed
  `QuicTransportParams` with RFC 9000 §18.2 defaults, validation, varint
  encode/decode via the TLS transport-parameters extension codec with
  duplicate/invalid rejection, `QuicNegotiatedTransportParams` negotiation
  (flow-control, stream-count, UDP payload, idle timeout, ACK delay, CID limit,
  migration flag), and `QuicConnection.with_negotiated_transport_params` /
  `flow_control_limits` to apply negotiated limits. Tests cover round trips,
  negotiation, invalid/duplicate/unknown parameters, and connection
  application.
- Test-loopback flake fix: `quic_advanced_tests` UDP polling loops now retry
  with a bounded sleep instead of breaking on the first `WouldBlock`, avoiding
  scheduling-sensitive failures under parallel test load.

## Implemented in T100

### QUIC
- Automatic transport parameter exchange: `ClientConfig`/`ServerConfig`
  accept `with_quic_transport_params`; the TLS 1.3 handshake includes the
  `quic_transport_parameters` extension (0x0039) in ClientHello and
  EncryptedExtensions, requires the peer extension in QUIC mode, rejects it in
  non-QUIC mode, rejects duplicate/malformed parameters and changed values
  across HelloRetryRequest, and exposes
  `Tls13Handshake.peer_quic_transport_params`.
- `QuicConnection` defaults to `quic_default_transport_params()`, automatically
  applies negotiated peer limits after the handshake (peer `initial_max_data` /
  stream data / stream counts, local receive limits, effective idle timeout,
  max UDP payload size, `disable_active_migration`, active connection ID limit)
  while preserving explicit `with_stream_limits` / `with_negotiated_transport_params`
  overrides, and exposes `local_transport_params`,
  `peer_transport_params`, `negotiated_transport_params`,
  `idle_timeout_ms`, `max_udp_payload_size`, `migration_allowed`,
  `active_connection_id_limit`, `stream_flow_limits`, `last_activity_ns`,
  `is_idle_timed_out`, and `check_idle_timeout`.
- Connection close/draining: `QuicConnection.close(now_ns, application,
  error_code, reason)` queues a single CONNECTION_CLOSE frame and enters
  closing; received CONNECTION_CLOSE records `QuicCloseInfo`
  (`close_info`, `close_error_code`) and enters draining with a 3*PTO bound
  (`is_draining`, `draining_until_ns`, `advance_draining`), ignoring packets
  while draining. Idle timeout closes the connection with `idle_timed_out`.
- Key-phase update coverage extended at connection level (both directions,
  Key Phase bit toggle 0->1->0) on top of the existing `QuicKeyPhaseState`;
  added advisory `QuicCongestionControl.pacing_delay_ns` /
  `QuicConnection.pacing_delay_ns` plus NewReno recovery-window/ECN/persistent
  congestion edge tests (pacing remains advisory, not a send scheduler).

### TLS / X.509 / HTTP
- `ClientTlsStream` now retains resumption metadata and exposes
  `take_session_tickets`, letting `HttpClient` harvest NewSessionTicket
  messages from responses on both HTTP/1.1 and HTTP/2 paths and cache the
  latest ticket per `host:port`.
- `HttpClient` automatically resumes TLS with cached unexpired tickets and, for
  `http/1.1` tickets with early-data allowance and a request fitting
  `max_early_data_size`, builds the request before the handshake and emits it
  as TLS 0-RTT early application data via `complete_io_with_early_data`. On
  rejection the cached early bytes are not treated as sent and the request is
  resent over 1-RTT; accepted early requests are not resent.
  Metrics/getters: `tls_resumptions`, `tls_early_data_offered`,
  `tls_early_data_accepted`, `tls_early_data_rejected`,
  `tls_tickets_stored`, `has_session_ticket`.
- Multi-record 0-RTT emission: `ClientConnection.complete_io_with_early_data`
  now chunks early data into 16 KiB TLS records; accepted-server reassembly
  sums multiple early records; server rejection skip bounds are configurable
  via `ServerConfig.with_early_data_rejection_bounds` (defaults 16 records /
  64 KiB, zero disables skipping) and skipped counts are exposed through
  `ServerConnection.early_data_discarded_records/bytes`.
- Added ticket edge tests for expired tickets, ALPN-mismatched tickets, and
  valid PSK resumption; loopback tests cover accepted multi-record 0-RTT HTTP
  requests, rejected 0-RTT request resend over 1-RTT, and fail-closed handshake
  when rejection skip bounds are zero. Revocation remains snapshot-based with
  the existing refresh helpers; no live fetch callback was added. At T100 the
  native OS keychain FFI was not implemented; T102 adds the opt-in
  `KeychainFfi` bridge and `KeychainProvider` helpers documented below, while
  `TrustStoreProvider` remains available unchanged.
- Offline fixture sanity: OpenSSL 3.6.3 CLI parses the PEM fixtures
  (`TEST_CERT_PEM`, `TEST_CHAIN_ROOT_PEM`, `TEST_CHAIN_LEAF_PEM`) and reports
  matching subjects/dates/fingerprints. No external TLS stack interop suite is
  wired into tests.

### HTTP/3 / Alt-Svc / QPACK
- Push-to-cache wiring: `H3ClientConnection` decodes static-QPACK promised
  request `:path` from PUSH_PROMISE into `H3ClientPush.path`;
  `HttpClient.cache_h3_push` stores cacheable pushed responses (RFC 9111
  `is_storable` + positive freshness lifetime) in the partitioned `HttpCache`
  keyed by origin URL, gated by `with_http3_push_cache` (default enabled) and
  counted by `h3_push_cache_stores`; loopback test fetches the pushed URL from
  cache without a second network request.
- Added push-policy/cancellation stream-table edge tests (MAX_PUSH_ID bounds,
  duplicate/parity/oversized push IDs, idempotent cancel, canceled push reuse,
  half-close/reset transitions), Alt-Svc precedence/expiry/clear/per-origin
  isolation/`"*"` wildcard-origin/an IPv6 authority tests, and additional RFC
  9204 dynamic QPACK tests (decoder instruction streams, zero/truncated
  instructions, static-name-reference insert, duplicate, capacity-zero inline
  literals, exact capacity boundary/eviction, oversized insert, literal
  fallback under capacity pressure).
- Added `h3_server_send_push_with_response_fields` so servers can attach
  cache-control/date headers to pushed responses while `h3_server_send_push`
  keeps its existing signature.

## Implemented in T102

### Opt-in native Keychain FFI bridge
- `keychain_bridge.c` implements raw-buffer macOS Security.framework calls
  (`SecItemCopyMatching`, `SecItemAdd`, `SecItemUpdate`, `SecItemDelete`) for
  generic-password items keyed by UTF-8 service + account bytes, plus isolated
  keychain helpers using `SecKeychainCreate`/`SecKeychainOpen`/`SecKeychainUnlock`
  with explicit passwords and no UI prompts. Status codes are numeric (`0`
  success, `-1` not found, `-2` unavailable, `-3` invalid argument, `-4` too
  large, `-5` denied, `-6` buffer too small, `-7` failure); loads use a
  two-call length probe plus caller-owned buffer, with no heap returns or JSON.
  Non-Apple builds compile stub symbols returning unavailable. Compiles cleanly
  with `clang -std=c11 -Wall -Wextra -Werror` on macOS and simulated non-Apple
  (`-U__APPLE__`) builds.
- `package.blood` declares the `ffi` symbol list, `keychain_bridge.c`, and
  macOS `Security` + `CoreFoundation` frameworks. `keychain_ffi.blood` declares
  `extern service KeychainFfi` with `needs { KeychainFfi }` only on opt-in
  Blood entry points; existing APIs, tests, and workspace consumers need no
  `allow_ffi` grant or `provide`.
- `keychain.blood` exposes safe APIs: `keychain_store_item`,
  `keychain_load_item` (`NotFound` typed error), `keychain_delete_item`,
  `keychain_platform_available` (constant symbol probe, no keychain access),
  `KeychainError`, `keychain_error_from_status`, service/account/data
  validation, isolated keychain helpers (`keychain_isolated_create`,
  `keychain_isolated_store_item`, `keychain_isolated_load_item`,
  `keychain_isolated_delete_item`), and PEM bundle adapters:
  `KeychainPemAccounts`/`keychain_pem_accounts` (`tls-cert:<label>` /
  `tls-key:<label>`), `KeychainPemBundle`, PEM validation/text helpers,
  `KeychainItemStore` with pure `InMemoryKeychain` and generic
  `keychain_store_pem_bundle`/`keychain_load_pem_bundle`/
  `keychain_delete_pem_bundle`, `KeychainProvider` namespace/store/load/delete
  and PEM methods, plus `TrustStoreProvider`-shaped adapter helpers
  (`keychain_trust_store_roots`, `keychain_trust_store_der_roots`,
  `KeychainProvider.trust_store_der_roots`, and
  `keychain_client_config_with_trust_store`). Existing filesystem/PEM and
  `TrustStoreProvider` paths are unchanged.
- `keychain_tests.blood` adds 7 pure tests covering key/account/data/label
  validation, status-code mapping, account naming, provider namespace
  construction, PEM validation/UTF-8 failure mapping, in-memory bundle
  round-trip/replacement/deletion, and malformed/corrupt input rejection. No
  in-tree test reads, writes, or prompts an OS keychain.

### T99 fuzz regression
- `x509_dns_matches` now fails closed when IDNA normalization fails and leaves
  raw non-ASCII bytes, before wildcard byte-suffix/prefix slicing, so malformed
  Unicode hostnames cannot split a UTF-8 scalar. Added regression test
  `t85 x509 dns matching rejects invalid non-ascii at utf8 boundaries` with
  U+FFFD and combining-mark host/pattern cases while preserving valid IDNA
  matching.

### T102 verification scope
- In-tree: `blood check crates/ae-net` clean; uncached `blood test crates/ae-net`
  294 passed / 294 executed; `blood check` workspace clean.
- Live isolated-keychain verification ran only in a standalone fixture copy of
  `blood-engine` outside the repository (temp copy with `allow_ffi: true` added
  to the copy's `ae-shell` `ae-net` dependency so the copy can `provide {
  KeychainFfi }`; not committed). Command: `BLOOD_NO_VERDICT_CACHE=1 blood test
  crates/ae-net --exact -k "fixture isolated keychain live store update load
  delete"` -> `picked=1 executed=1 passed=1 failed=0`; availability probe
  `[KeychainFfi] platform_available()` -> `picked=1 passed=1`. The fixture test
  created a temporary isolated keychain file with an explicit password, stored
  and updated a generic-password item via `SecItemUpdate`, loaded separate
  cert/key items, verified missing item -> `NotFound`, wrong password ->
  `Denied` without UI, deleted and verified `NotFound` afterwards; `security
  list-keychains` before/after was unchanged. Live default login-keychain
  operations, ACL prompts, and non-macOS native backends remain unverified.

## Implemented in T105

### Encrypted DNS resolver transports
- `ResolverTransport` now has real `.DnsOverHttps`, `.DnsOverTls`, and
  `.DnsOverQuic` variants alongside unchanged `.Plaintext`; `resolve_with`,
  `resolve_doh`, `resolve_dot`, `resolve_doq`, and `resolve_with_config`
  expose resolution with endpoint parsing and caller-supplied timeouts.
- DoH (RFC 8484) sends HTTP/1.1 POST `application/dns-message` over TLS with
  ALPN `http/1.1` to `https://host[:port]/path` (default port 443, default path
  `/dns-query`), requires a 2xx response and `application/dns-message`
  Content-Type, and decodes fixed-length, close-delimited, and chunked bodies
  through the in-crate HTTP/1.1 codec. It accepts a zero DNS ID in addition to
  the query ID for DoH responses.
- DoT (RFC 7858) uses 2-octet length-prefixed DNS messages over TLS with exact
  ALPN `dot` on port 853 by default (`tls://`/`dot://` accepted).
- DoQ (RFC 9250) uses the protected `QuicConnection` state machine over a real
  loopback-capable UDP socket, ALPN `doq`, DNS Message ID 0, one
  client-initiated bidirectional stream per query, 2-octet length-prefixed
  messages, stream FIN, reset detection, and bounded deadline polling.
- `ResolveError` adds `Transport`, `Tls`, `Quic`, `HttpStatus`, `ContentType`,
  and `Timeout` with `std.Show`; plaintext `resolve` is unchanged.
- `resolve_with_config` preserves caller TLS verifier/roots and other
  `ClientConfig` fields while enforcing the selected transport's ALPN token
  and drawing entropy from `std.sys.Random` only when absent.
- `dns_loopback_tests.blood` adds loopback tests for DoH/DoT/DoQ success and
  DoH status/content-type/malformed/truncated/timeout, DoT
  malformed/truncated/timeout, DoQ malformed/truncated/timeout, plus a pinned
  verifier test proving `resolve_with_config` honors the caller configuration.
  Server fixtures are spawned on ephemeral 127.0.0.1 ports using the
  in-crate test certificate and bounded stalls.

### T105 verification scope
- In-tree: `blood check crates/ae-net` clean; uncached `blood test crates/ae-net`
  304 passed / 304 executed; `blood check` workspace clean.
- Loopback tests only: no external resolver, external network, or interop test
  was run. DoH/DoT/DoQ loopback servers use the test-only self-signed
  `TEST_CERT_PEM` fixture and the in-crate TLS/QUIC stacks.

## Implemented in T114

### DoH over HTTP/3 and compressed responses
- `ResolverOptions` gains `doh_http3: bool` (default `false`, taking
  precedence over `doh_http2` when both are set) and convenience
  `resolve_doh_http3` (RFC 8484 GET over the `HttpClient` HTTP/3 path).
  `resolver_doh_http_client_resolve` now serves both the HTTP/2 and HTTP/3
  paths; the HTTP/3 path builds the in-crate `HttpClient` with the caller
  `ClientConfig`, forces `with_http3(true)` over protected QUIC, supports GET
  and POST, and preserves caller TLS verification/entropy configuration.
- Loopback tests add an HTTP/3 DoH server on an ephemeral UDP loopback port
  using the in-crate QUIC/TLS stacks and test certificate: `resolve_doh_http3`
  GET success (two queries on one connection) and explicit
  `ResolverOptions { doh_http3: true, doh_method: .Post }` with a pinned
  verifier via `resolve_with_config_options`.
- Added a dedicated HTTP/1.1 DoH loopback test for `Content-Encoding: gzip`
  and `deflate` responses using deterministic stored-block test encoders and
  verifying decoded A/AAAA answers.

### HTTPS revocation fetch trust configuration and OCSP nonce
- `x509.blood` adds `x509_fetch_crl_with_config`,
  `x509_fetch_ocsp_with_config`, and
  `x509_fetch_revocation_plan_with_config`, which accept a caller
  `ClientConfig` (pinned verifier, explicit DER/PEM roots, or trust-store
  provider) and use it with `HttpClient.with_tls_config`. Configs without an
  entropy seed draw OS entropy, and an empty ALPN list is normalized to
  `h2` + `http/1.1`; caller-supplied pins/roots and ALPN are otherwise
  preserved. At T114 the default fetch helpers remained structural; T151
  changes those defaults to platform-PEM issuer verification.
- `revocation_fetch_tests.blood` adds a loopback TLS 1.1 HTTP test server
  (test certificate fixture) verifying fetched CRL and OCSP responses over
  HTTPS with a pinned verifier and with an explicit trust-root store, a
  configured refresh plan fetch, and rejection with both a wrong pin and a
  wrong root leaving the revocation material unchanged.
- `x509_build_ocsp_request_with_nonce` encodes the `id-pkix-ocsp-nonce`
  (1.3.6.1.5.5.7.48.1.2) request extension (`[2] EXPLICIT Extensions`,
  DER-wrapped OCTET STRING nonce) and rejects nonce lengths outside 1..32
  bytes (RFC 8954 §2). Tests decode the DER structure and nonce bytes and
  check bounds. During the response side, OCSP response nonce echo/freshness
  is not yet enforced, and `requestorName` is still absent.

## Implemented in T119

### OCSP request/response hardening and per-plan TLS config
- `x509.blood`: `x509_build_ocsp_request_full(subject, issuer, nonce,
  requestor_name_der)` encodes optional nonce and optional `[1] EXPLICIT
  GeneralName` `requestorName`, validating a single context-specific
  GeneralName DER value; `x509_ocsp_requestor_name_directory_name(subject_der)`
  wraps a Name as `directoryName [4]` for callers.
- `X509OcspResponse` now exposes `response_nonce` parsed from the
  `id-pkix-ocsp-nonce` response extension (duplicate/malformed/bounds 1..32
  rejected) plus `x509_ocsp_response_nonce`. New verifiers
  `x509_verify_ocsp_response_nonce` (missing required, mismatch, present
  without request nonce), `x509_verify_ocsp_response_freshness` (successful
  status, `producedAt` future/age bounds, SingleResponse thisUpdate/nextUpdate
  bounds), and `x509_verify_ocsp_response_for_request` combine echo and
  freshness checks.
- `x509_fetch_ocsp_verified` / `x509_fetch_ocsp_verified_with_config` fetch and
  append an OCSP response only after parse, nonce echo, and freshness checks;
  missing/mismatched/stale responses are rejected with prior material
  unchanged (loopback-tested).
- `X509RevocationRefreshPlan.with_client_config` pairs a plan with a caller
  `ClientConfig`; `x509_fetch_configured_revocation_plan` consumes it.
  `ServerConfig.refresh_client_auth_revocation_material_from_network_with_config`
  refreshes client-auth revocation material with a caller TLS configuration
  (pinned verifier/roots/trust store), installing atomically only on success
  and preserving the previous snapshot on failure (pinned-trust loopback test
  covers success and wrong-pin failure).

### Resolver session resumption and EDNS auto-attach
- `ClientConnection.collect_session_tickets` ingests pending post-handshake
  NewSessionTicket messages and returns derived tickets.
- `ResolverOptions.dot_resume` and `resolve_dot_resumed` harvest the first DoT
  connection's ticket and offer it on the second connection for PSK
  resumption; loopback test uses a shared server ticket store and verifies the
  first full handshake plus second resumed handshake.
- `ResolverOptions.doh_resume` does the same for HTTP/1.1 DoH (new connection
  per query, second resumes via PSK); loopback-tested.
- `ResolverOptions.edns` / `edns_do_bit` attach an EDNS(0) OPT record
  (`DnsEdns.new()`, 1232-byte payload, optional DO bit) through
  `resolver_build_query` across HTTP/1.1 DoH, HTTP/2/HTTP/3 DoH client paths,
  DoT reuse/resume, and DoQ; loopback tests require OPT + DO on DoT and
  HTTP/1.1 DoH and verify queries without EDNS are rejected by the test
  server.

### T119 verification scope
- In-tree: `blood check crates/ae-net` clean; uncached `blood test crates/ae-net`
  329 passed / 329 executed; `blood check` workspace clean.
- Loopback tests only: no external DNS/TLS/OCSP/CRL endpoint was contacted.

## Implemented in T108

### DNS wire codec and resolver transports
- EDNS(0) OPT pseudo-RR helpers in `dns.blood`: `DnsEdns`/`DnsEdnsOption`,
  `DnsEdns.new`, `build_query_with_edns` (ARCOUNT=1, UDP payload size >= 512,
  extended RCODE/version/DO bit, bounded option TLV encoding),
  `parse_edns` (sections/items framing, options, duplicate-OPT rejection) and
  `dns_extended_rcode`. Resolver query builders do not automatically add OPT.
- DoH: `DohMethod.Post`/`.Get`, `doh_get_target` (unpadded base64url
  `?dns=`), HTTP/1.1 GET support via `resolve_doh_get`, and an opt-in
  HTTP/2-capable path through the existing `HttpClient`/HPACK connection pool
  (`resolve_doh_http2`, `ResolverOptions.doh_http2`; ALPN `h2` with
  `http/1.1` fallback, GET and POST request construction, redirect disabled).
  HTTP/1.1 DoH now decodes gzip/deflate/br `Content-Encoding` bodies via
  `ae.codec` (H2 path inherits `HttpClient` decoding; br added in T228).
- DoT: `resolve_dot_reused`/`ResolverOptions.dot_reuse` reuses one TLS
  connection for A and AAAA queries (RFC 7858 connection reuse); default
  `resolve_with` still opens one connection per query.
- DoQ: `resolve_doq_addresses` plus internal endpoint address-list failover
  splits the remaining deadline across untried addresses; `resolve_doq` also
  fails over across addresses returned for its endpoint host.
- Retry policy: `ResolverRetryPolicy` (`none`, 3-attempt default) and
  `resolve_with_retry`/`resolve_with_options` retry bounded retryable failures
  (timeout, IO, transport, HTTP 5xx) with backoff inside the shared overall
  timeout; default `resolve_with` remains single-attempt.
- Loopback tests added in `dns_loopback_tests.blood` for DoH GET success, DoH
  HTTP/2 success over one reused TLS/H2 connection, DoH retry drop-then-success
  and retry-disabled failure, DoT connection reuse on one connection, DoQ
  dead-then-live address failover, plus unit tests for EDNS(0), GET targets,
  and retry/option defaults.

### TLS/X.509 revocation fetch and keychain helper
- `x509.blood`: atomic validated `X509RevocationMaterial.refresh_from_der`,
  `x509_build_ocsp_request` (SHA-256 CertID OCSPRequest DER),
  `X509RevocationFetchError`, HttpClient-backed helpers
  `x509_fetch_crl` (GET) and `x509_fetch_ocsp` (POST
  `application/ocsp-request`) using the in-crate `HttpClient` with caller
  timeout budgets and status/body/parse validation, plus
  `X509RevocationRefreshPlan`/`X509OcspRefreshTarget` and
  `x509_fetch_revocation_plan`.
- `tls.blood`: `ServerConfig.with_client_auth_revocation_refresh`,
  `ServerConfig.clear_client_auth_revocation_refresh`,
  `ServerConfig.client_auth_revocation_material_counts`, and explicit
  `ServerConfig.refresh_client_auth_revocation_material_from_network` which
  atomically installs freshly fetched material only on success and preserves
  the previous snapshot on failure. Existing snapshot/refresh helpers and
  handshake behavior are unchanged.
- `keychain.blood`: opt-in
  `KeychainProvider.client_config_with_trust_store(alpn, label)` helper
  (calls existing keychain trust store adapter only behind `KeychainFfi`; no
  existing test requires FFI).
- `revocation_fetch_tests.blood` adds loopback plaintext HTTP tests for CRL
  GET and OCSP POST success (local DER fixtures plus recorded request
  headers/body), 404 status, malformed CRL/OCSP bodies,
  empty request/body, timeout, refresh plan fetch, `ServerConfig` refresh
  wiring, failure snapshot preservation, invalid URL rejection, and
  deterministic OCSP request construction.

### T108 verification scope
- In-tree: `blood check crates/ae-net` clean; uncached `blood test crates/ae-net`
  317 passed / 317 executed; `blood check` workspace clean.
- Loopback tests only: no external DNS/TLS/OCSP/CRL endpoint was contacted.
  H2 DoH and revocation fetches use the in-crate TLS/HTTP stacks and test-only
  fixtures; revocation fetch loopback is cleartext HTTP.

## Implemented in T123

### HTTP proxy transport for `HttpClient` and DoH
- `proxy.blood` adds `ProxySettings` (`config: ProxyConfig`, Basic
  `username`/`password`, `bypass: Vec<str>`) with `direct`, `http`,
  `from_url` (`http://[user[:pass]@]host[:port]`, percent-decoded userinfo,
  IPv6 bracket support, default port 80), `from_pac_result` (reuses
  `parse_pac_result`), `with_basic_auth`, `with_bypass`, `with_bypass_csv`,
  `should_bypass` (wildcard, exact host, host:port, domain/leading-dot suffix,
  case-insensitive), `identity` (normalized endpoint plus username and a
  SHA-256 auth digest, never the plaintext password), and
  `basic_authorization` (RFC 7617 `Basic` header). `ProxyError` adds typed
  `HttpStatus(u16)` (any non-2xx HTTPS CONNECT response, including 407),
  `InvalidUrl(str)`, and `UnsupportedScheme(str)` variants; `ClientError` adds
  `Proxy(ProxyError)`.
- `HttpClient.with_proxy(settings)`, `with_http_proxy(url)` (parses and rejects
  bad/unsupported URLs), `without_proxy()`, and `proxy_settings(host, port)`
  configure the transport. `fetch_once` resolves bypass rules, keys the pool
  with `ConnectionKey.proxy = Some(identity)` (or `None` for direct/bypassed
  requests), so proxied and direct pooled connections cannot mix even when the
  same client toggles proxying. Redirects recompute proxy selection per hop.
- Plain `http://` requests through a selected HTTP proxy connect to the proxy
  and send absolute-form request targets (`GET http://host[:port]/path`) with
  the origin `Host` header and `Proxy-Authorization: Basic ...` when configured;
  the proxy strips/forwards to the origin in loopback tests and client response
  parsing is unchanged. A plain proxy 407 surfaces as an HTTP response status
  407 (not a tunnel error).
- `https://` requests through a selected HTTP proxy open a TCP connection to
  the proxy, send `CONNECT target:port HTTP/1.1` with `Host` and optional
  `Proxy-Authorization`, parse the response head bytewise within the connect
  budget (handling 1xx, non-2xx -> `ClientError.Proxy(ProxyError.HttpStatus)`,
  early EOF/partial head -> `MalformedResponse`, timeout -> `Timeout(Connect)`),
  then run the existing TLS 1.3 handshake and HTTP/1.1 or HTTP/2 flow over the
  tunnel. When a proxy is active, ALPN `h3` is filtered out and the HTTP/3 /
  Alt-Svc paths are skipped so TLS traffic uses the TCP CONNECT tunnel over
  `h2`/`http/1.1` (HTTP/3/MASQUE proxying is not implemented). SOCKS5 selection
  returns typed `ProxyError.UnsupportedScheme("socks5")` instead of dialing
  direct.
- `ResolverOptions.doh_proxy: Option<ProxySettings>` routes DoH through the
  in-crate `HttpClient` (`h2` + `http/1.1` ALPN, GET/POST, existing TLS
  verifier/entropy config) with the configured proxy, including CONNECT
  tunneling for the HTTPS resolver endpoint. This applies to DoH HTTP/2 and
  HTTP/3 options when a proxy is configured (the HTTP/3 request falls back to
  the TCP CONNECT tunnel; no QUIC proxy transport). Because `ResolverOptions`
  now carries `Option<ProxySettings>`, it is no longer `Copy` (it derives
  `Eq`); callers that previously relied on implicit copies should clone.
- Loopback tests (`proxy_tests.blood`, `proxy_test_server.blood`,
  `dns_loopback_tests.blood`, and `proxy.blood`) cover: plain HTTP absolute-form
  forwarding with Basic auth and origin request rewrite; CONNECT tunnel to a
  loopback TLS origin with target/Host/auth assertions; 407 typed rejection;
  upstream tunnel failure 502; malformed partial CONNECT response; stalled
  CONNECT timeout; bypass-list direct fetch; proxy-aware pool-key separation
  across `with_proxy` -> `without_proxy`; SOCKS5 typed rejection; URL parsing
  and bypass/PAC helper units; and DoH-over-proxy loopback resolution (two
  queries over two CONNECT tunnels with proxy auth). All loopback only.

## Implemented in T127

### SOCKS5 proxy transport and bypass refinements
- `ProxySettings.from_url` now accepts `socks5://` and `socks5h://` URLs
  (default port 1080, percent-decoded userinfo, IPv6 bracket support) in
  addition to `http://`; `socks5h` and `socks5` both send the target hostname
  to the proxy (remote resolution). Added `ProxySettings.socks5(host, port)`.
  `ProxySettings.identity()` already produced `socks5://` identities including
  endpoint, username, and hashed credentials; it is now used for pool keys and
  redirects.
- `HttpClient` now implements the client half of RFC 1928/1929 in
  `connect_socks5_tunnel`: TCP connect to the proxy under the connect-stage
  timeout; greeting offers no-auth plus username/password when credentials are
  configured; validates the selected method (`0x00` no-auth, `0x02`
  username/password, `0xFF` -> `SocksFailure(0xFF)`, unsupported methods ->
  `SocksFailure(method)`); performs RFC 1929 auth and maps nonzero status to
  `SocksFailure(status)`; sends CONNECT for the target hostname/IPv4/IPv6 and
  port; parses the reply (`REP != 0` -> `SocksFailure(rep)`, truncated or
  malformed replies -> `MalformedResponse`); all handshake reads/writes are
  bounded by the connect budget and timeouts surface as `Timeout(Connect)`.
  After the tunnel is established, plain HTTP uses origin-form request targets
  with no `Proxy-Authorization` header, and HTTPS runs the existing TLS/HTTP
  stack over the tunnel (ALPN `h3` filtered when a proxy is active).
- Pool keys isolate SOCKS5 proxies by identity (endpoint + username + auth
  digest), redirects recompute bypass/proxy selection per hop, and
  `ResolverOptions.doh_proxy` accepts SOCKS5 settings so DoH resolves over
  SOCKS5 CONNECT tunnels.
- Bypass rules add IPv4 CIDR entries (`10.0.0.0/8`, prefix 0–32, IPv4 literal
  hosts only) and port wildcards (`host:*`, leading-dot domain `:*`, and
  `*:port`), in addition to exact host, `host:port`, domain suffix, and `*`.
- Loopback tests (`proxy_tests.blood`, `proxy_test_server.blood`,
  `dns_loopback_tests.blood`, `proxy.blood`) add a deterministic SOCKS5 test
  server (relay, method rejection, CONNECT failure reply, malformed/truncated
  method reply, stall) and cover: plain HTTP via SOCKS5 origin-form tunnel
  with host/port/request assertions; HTTPS via SOCKS5 tunnel with userpass auth
  to the pinned-coverage TLS fixture; auth failure (`SocksFailure(1)`), method
  rejection (`SocksFailure(0xFF)`), CONNECT failure (`SocksFailure(5)`),
  malformed reply (`MalformedResponse`), stalled handshake
  (`Timeout(Connect)`); bypass direct fetch; per-hop redirect with bypass;
  proxied/direct pool separation; `socks5://`/`socks5h://` URL/identity/PAC
  units; CIDR/port-wildcard bypass units; and DoH over SOCKS5 (two queries
  over two tunnels). All loopback only; no external network.

## Implemented in T130

### HTTPS (TLS) proxy transport
- `proxy.blood` adds `ProxyConfig.HttpsConnect { host, port }`,
  `ProxySettings.https(host, port)`, and `ProxySettings.from_url` support for
  `https://[user[:pass]@]host[:port]` (default port 443, percent-decoded
  userinfo, IPv6 bracket support). `identity()` returns an `https://` identity
  including endpoint, username, and hashed credentials (never the plaintext
  password), so pooled connections and redirects isolate HTTPS proxies from
  HTTP/SOCKS5/direct connections.
- `tls.blood` adds an internal record-wire abstraction (`TlsWire`, raw or
  nested inside an established outer `ClientTlsStream`) and a public
  `ClientConnection.complete_io_nested` helper that runs a TLS 1.3 client
  handshake inside an existing outer client TLS stream (TLS-in-TLS), reusing
  the same handshake/record logic as the raw path. The raw `complete_io` /
  `complete_io_with_early_data` behavior is unchanged.
- `HttpClient` dials an `https://` proxy by opening TCP to the proxy and
  completing a TLS 1.3 handshake to the proxy host (SNI proxy host, ALPN
  forced to `http/1.1`, dedicated entropy nonce, using the client's configured
  TLS verifier/roots and entropy), sends `CONNECT target:port HTTP/1.1` with
  `Host` and optional `Proxy-Authorization: Basic ...` over that TLS stream,
  and parses the response (1xx skipped, non-2xx including 407 ->
  `ClientError.Proxy(ProxyError.HttpStatus)`, early EOF/partial head ->
  `MalformedResponse`, stall -> `Timeout(Connect)`). Both plain HTTP and HTTPS
  targets use CONNECT through a TLS proxy; HTTPS targets then run the nested
  TLS 1.3 handshake to the target inside the tunnel, while plain HTTP targets
  send origin-form requests directly over the proxy TLS stream. HTTP/3/Alt-Svc
  are bypassed when a proxy is active as before.
- `Transport` tracks an optional outer TLS stream (`tls_outer`) alongside the
  endpoint/proxy TLS stream (`tls_conn`) and shuttles application records
  through both layers for nested TLS writes, reads, pending KeyUpdate/alerts,
  and close_notify. Pool keys, bypass, redirects, and `ResolverOptions.doh_proxy`
  use the same proxy selection path; DoH over an HTTPS proxy is loopback-tested.
- Loopback tests (`proxy_tests.blood`, `proxy_test_server.blood`,
  `dns_loopback_tests.blood`, `proxy.blood`) add a TLS proxy harness
  (`pt_start_https_proxy`) and TLS raw response server (`pt_start_https_raw`)
  using the existing test certificate fixture, covering: HTTPS proxy CONNECT
  tunnel to a plain HTTP origin with origin-form target; HTTPS proxy CONNECT
  tunnel to an HTTPS origin with nested TLS and Basic proxy auth; 407 typed
  rejection; upstream 502 typed rejection; malformed partial CONNECT response;
  stalled CONNECT timeout; bypass direct fetch; redirect recomputing proxy per
  hop; proxied/direct pool separation; DoH over an authenticated HTTPS proxy
  (two queries over two tunnels); and `https://` URL/identity units. All
  loopback only.

## Implemented in T135

### Dedicated proxy TLS trust configuration
- `ProxySettings` carries optional `tls_config: Option<ClientConfig>`
  (`ProxySettings.with_tls_config`, `ProxySettings.proxy_tls_config`).
  For `https://` proxies that configuration verifies the proxy certificate
  independently of the target TLS configuration (its own pin/roots/entropy);
  `None` preserves the prior behavior of using the client's target TLS config.
  `ProxySettings.identity()` marks dedicated-trust HTTPS proxies
  (`|tls=separate`) so pooled connections with and without dedicated proxy
  trust do not mix.
- `HttpClient.with_proxy_tls_config(config)` / `without_proxy_tls_config()` /
  `proxy_tls_config()` provide a client-level override that takes precedence
  over `ProxySettings.tls_config`; origin-server TLS still uses the client's
  target `tls_config`. `ProxySettings` still implements `Eq` (presence of a
  dedicated proxy config participates) and `ResolverOptions` keeps `Eq`.
- `HttpClient.open_proxy_tunnel(target_host, target_port, settings, deadline)`
  exposes the existing proxy CONNECT/SOCKS5/TLS-proxy tunnel logic as a typed
  `ProxyTunnel { raw, outer: Option<ClientTlsStream> }` for non-HTTP protocols.

### IPv6 CIDR bypass
- `ProxySettings.should_bypass` now matches IPv6 CIDR entries
  (`2001:db8::/32`, `fd00:1234::/64`, `::1/128`, `::/0`, bracketed hosts)
  in addition to IPv4 CIDR, with prefix bounds `0..=128` and malformed entries
  ignored. IPv4 behavior is unchanged.

### DoT resolver proxy support
- `ResolverOptions.dot_proxy: Option<ProxySettings>` routes DNS-over-TLS
  through `http://`, `https://`, or `socks5://` CONNECT tunnels before the
  DoT TLS handshake (ALPN `dot`). It applies to one-shot queries, reused DoT
  connections (`dot_reuse`), and resumed connections (`dot_resume`). For
  HTTPS proxies the DoT handshake is nested inside the proxy TLS stream using
  `ClientConnection.complete_io_nested`; dedicated proxy TLS trust from
  `ProxySettings.tls_config` applies automatically. Loopback tests cover DoT
  through HTTP proxy with Basic auth, HTTPS proxy, SOCKS5 relay, and DoT
  connection reuse over one proxy CONNECT tunnel.
- DoQ and plaintext DNS still have no proxy option (documented below).

### External OpenSSL 3.6.3 loopback interop probes (not in default suite)
- Standalone probe sources were kept outside the repo in
  `/private/var/folders/f4/7r6qlts50lj6_rncg4jffq140000gn/T/opencode/`
  (`openssl_probe.blood`, `openssl_probe_server.blood`) and temporarily copied
  into `crates/ae-net` for filtered runs only, then removed. Fixtures were
  extracted from `test_tls_fixture.blood` into `test_cert.pem`/`test_key.pem`
  under the same temp directory.
- Blood client against `openssl s_server` (TLS 1.3, `-alpn http/1.1 -www`,
  `127.0.0.1:18843`): handshake succeeded with ALPN `http/1.1`, pinned peer
  certificate matched `TEST_CERT_PEM`, and a TLS-protected
  `GET / HTTP/1.1` received `HTTP/1.0 200 ok`; a second connection with the
  wrong pin (`TEST_PROXY_CERT_PEM`) failed closed (`Err`).
- Blood client against `openssl s_server -tls1_2` (`127.0.0.1:18844`): TLS 1.3
  handshake failed closed with `TLS alert: protocol_version`.
- `openssl s_client` (`-tls1_3 -servername localhost -CAfile test_cert.pem
  -alpn http/1.1 -verify_return_error -ign_eof`) against a Blood
  `ServerConnection` (`127.0.0.1:18845`, `TEST_CERT_PEM`/`TEST_KEY_PEM`):
  `Verification: OK`, `Protocol: TLSv1.3`, `Cipher is
  TLS_AES_128_GCM_SHA256`, `Peer signature type: rsa_pss_rsae_sha256`,
  `ALPN protocol: http/1.1`, `Verify return code: 0 (ok)`, and the Blood
  server's `HTTP/1.1 200 OK` response body `ok` was received.
- Exact commands: extract fixtures with Python from `test_tls_fixture.blood`
  to `$T` (the temp dir above), run
  `openssl s_server -accept 127.0.0.1:18843 -cert $T/test_cert.pem -key
  $T/test_key.pem -tls1_3 -alpn http/1.1 -www -quiet` and
  `openssl s_server -accept 127.0.0.1:18844 -cert $T/test_cert.pem -key
  $T/test_key.pem -tls1_2 -www -quiet`, then
  `BLOOD_NO_VERDICT_CACHE=1 blood test crates/ae-net -k "openssl interop probe"
  --show-output` (2 executed, 2 passed). For the reverse direction copy
  `openssl_probe_server.blood` into `crates/ae-net` and run the same command
  with `-k "openssl interop probe openssl client"` (1 executed, 1 passed).
  OpenSSL version: `OpenSSL 3.6.3 9 Jun 2026 (Library: OpenSSL 3.6.3 9 Jun
  2026)`; all servers/clients were loopback-only.
- No external QUIC/HTTP3/DNS interop was attempted; only TLS 1.3/HTTP/1.1
  loopback interoperability against the local OpenSSL CLI is evidenced.

## Remaining gaps (honest list)

### TLS/X.509
- Keychain support is opt-in and only isolated-keychain live-verified; the
  default login-keychain path (`keychain_store_item`/`load_item`/`delete_item`)
  has no in-tree live test (no prompts/login-state dependency) and no default
  trust-store auto-integration (use `KeychainProvider`/adapter helpers plus
  `allow_ffi: true` + `provide { KeychainFfi }` explicitly). Non-macOS builds
  only return `Unavailable`; Linux/Windows secret-store bridges, Data
  Protection keychain semantics, and biometric/ACL UI policies are not
  implemented. The shared workspace does not grant `allow_ffi` on `ae-net`
  edges, so in-tree tests cannot provide `KeychainFfi`; adding an embedder FFI
  root requires that manifest grant.
- `ServerConfig` revocation remains snapshot-based with explicit refresh
  helpers (no arbitrary function-pointer callback hook; function types are not
  `Portable` in Blood and would break threaded `ServerConfig` tests). T108 adds
  explicit live OCSP/CRL fetch helpers and a configured plan refreshed only by
  calling `refresh_client_auth_revocation_material_from_network` (or the T119
  `_with_config` variant); there is no in-handshake fetch or
  timed/background auto-refresh scheduler. T114 adds
  `_with_config` fetch/plan variants supporting pinned verifiers and explicit
  trust roots over HTTPS (loopback-tested). T119 adds per-plan TLS
  configuration (`X509RevocationRefreshPlan.with_client_config`,
  `x509_fetch_configured_revocation_plan`, and
  `ServerConfig.refresh_client_auth_revocation_material_from_network_with_config`)
  and OCSP `requestorName` encoding plus response nonce echo/freshness
  verification with verified fetch helpers; loopback revocation tests cover
  both cleartext HTTP and pinned/root-trusted HTTPS. T151 changes the default
  `x509_fetch_crl`/`x509_fetch_ocsp`/`x509_fetch_ocsp_verified` and default
  revocation-plan refresh helpers to platform-PEM issuer verification (explicit
  `_with_config` variants keep pinned/roots/trust-provider trust);
  `ServerConfig` still has no in-handshake or timed/background auto-refresh
  scheduler.
- Seeded deterministic ECDSA (P-256/P-384/P-521) and seeded RSA-PSS
  derivations are unaudited.
- HTTP client 0-RTT early data is limited to tickets whose ALPN is
  `http/1.1` and requests fitting `max_early_data_size`; HTTP/2 early request
  encoding is not attempted. Server rejection skip defaults remain 16 records /
  64 KiB (now configurable) rather than the full ticket-advertised allowance.
- CRL/OCSP/PSS/ECDSA fixtures are generated locally; only offline OpenSSL CLI
  parsing and the T135 loopback OpenSSL 3.6.3 TLS 1.3/HTTP 1.1 interop probes
  were checked. There are still no BoringSSL/NSS/Schannel or public-endpoint
  interop suites, and no external client-certificate/OCSP/CRL interop tests.

### QUIC
- Still a compact protected state machine rather than full RFC 9000/9001/9002:
  frame packing/multiplexing remains simplified; congestion recovery is
  NewReno-style plus an advisory pacing helper (no enforced pacing scheduler or
  full RFC 9002 recovery). Transport parameters auto-exchange and negotiated
  limits are now implemented; 0-RTT early data still uses the cached ticket
  suite and conservative defaults before peer parameters arrive.
- Key-phase updates are supported and connection-tested; automatic rotation
  remains count-based (`with_key_phase_limit`) rather than time-based.
- Connection close/draining and idle-timeout state transitions are modeled
  with 3*PTO draining bounds; closing a connection before 1-RTT keys exist does
  not emit a long-header close frame.
- No external interop tests against independent QUIC stacks; no interop
  tooling is assumed available offline.

### HTTP/3
- Alt-Svc auto-upgrade/fallback and dynamic QPACK are implemented on the
  `HttpClient` path; HTTP/3 still requires a client entropy seed and remains
  opt-in for forcing via `with_http3(true)` (automatic discovery uses Alt-Svc
  entries and is on by default unless disabled with `without_alt_svc()`).
- Dynamic QPACK implements blocked-stream parking/retry and capacity
  backpressure for the integrated client path, but encoder dynamic insert
  acknowledgment heuristics remain compact (no full RFC 9204 blocked-stream
  drain scheduler or dynamic-table size tuning beyond SETTINGS/literal
  fallback).
- Server push can be consumed via `take_h3_pushes`/`poll_h3_pushes`, decoded
  with dynamic QPACK, and cacheable pushes are stored in the partitioned cache;
  promised `:path` extraction decodes static-QPACK PUSH_PROMISE blocks only, so
  dynamic-QPACK-encoded promises are consumed without a cache path. Push policy
  heuristics beyond MAX_PUSH_ID/CANCEL_PUSH and RFC 9111 storability (such as
  per-resource push prioritization or automatic cancellation policy) are not
  implemented.
- Legacy static H3 helpers remain in-tree (documented as static-mode/codec
  compatibility building blocks used by direct tests and static loopback test
  servers); no external HTTP/3 interop tests.

### DNS resolver transports
- No system resolver integration: resolver selection is explicit by endpoint;
  the OS resolver (`std.sys.Dns.resolve`) is only used to resolve a non-IP,
  non-`localhost` resolver endpoint hostname. T151 makes the default encrypted
  DNS transports (DoH/DoT/DoQ) verify issuers against the platform PEM trust
  bundle and fail closed on missing bundles or untrusted issuers;
  `resolve_with_config`/`resolve_with_config_options` continue to accept
  explicit pinned/root/trust-provider configurations. There is still no OS
  system-resolver selection integration beyond explicit endpoints.
- EDNS(0) OPT encode/parse helpers exist, and T119 adds automatic OPT
  attachment via `ResolverOptions.edns` / `edns_do_bit` (payload size 1232,
  optional DO bit) across resolver transports; per-resolution custom EDNS
  payload size/options are not exposed through `ResolverOptions`, and there is
  still no DNSSEC validation, TSIG, EDNS COOKIE/ECS policy, or DNS message ID
  randomization beyond the 16-bit query ID for DoH/DoT (DoQ uses ID 0 per RFC
  9250).
- DoH supports HTTP/1.1 POST/GET, an opt-in HTTP/2 path through the in-crate
  `HttpClient` pool (HTTP/2 GET loopback-tested with connection reuse), and an
  opt-in HTTP/3 path (`ResolverOptions.doh_http3` / `resolve_doh_http3`,
  loopback-tested GET and pinned-config POST over protected QUIC). T123 adds
  HTTP proxy support for `HttpClient` and opt-in `ResolverOptions.doh_proxy`
  DoH routing through `HttpClient` over CONNECT tunnels (loopback-tested with
  Basic proxy auth); T127 extends the same transport to SOCKS5 proxies
  (`socks5://`/`socks5h://`, RFC 1928 no-auth and RFC 1929 userpass) for plain
  HTTP, HTTPS, and DoH (loopback-tested), and adds IPv4 CIDR and
  `host:*`/`*:port` bypass rules. T135 adds IPv6 CIDR bypass entries
  (`2001:db8::/32` etc.), dedicated proxy TLS trust configuration independent
  of the target trust configuration (`ProxySettings.tls_config` /
  `HttpClient.with_proxy_tls_config`), and `ResolverOptions.dot_proxy` DoT
  routing over HTTP/HTTPS/SOCKS5 CONNECT tunnels (including `dot_reuse`;
  loopback-tested). HTTP/3/QUIC through a proxy
  (MASQUE/CONNECT-UDP) is not implemented and DoH with `doh_proxy` still falls
  back to the TCP CONNECT path with `h2`/`http/1.1`, bypassing the custom
  HTTP/1.1 DoH `doh_resume` path. Proxy transport supports HTTP and HTTPS
  (`https://`, TLS to the proxy with CONNECT) proxy URLs, only HTTP Basic proxy
  auth for HTTP/HTTPS proxies (no Digest/NTLM/Negotiate), and only SOCKS5
  CONNECT with no-auth or username/password auth (no GSSAPI, BIND, or UDP
  ASSOCIATE). CIDR bypass supports IPv4 and IPv6; there is still no PAC
  fetching or in-client `PacEvaluator` invocation (only
  `ProxySettings.from_pac_result` parsing of a host-provided result). DoQ and
  plaintext resolver transports have no proxy option; DoT supports
  `ResolverOptions.dot_proxy` for HTTP/HTTPS/SOCKS5 proxies (T135). HTTPS proxy
  TLS uses `ProxySettings.tls_config` (or the `HttpClient` client TLS
  configuration when not set; `HttpClient.with_proxy_tls_config` overrides
  both), forces ALPN `http/1.1` to the proxy, and does not use proxy TLS
  session resumption or 0-RTT over the nested tunnel; nested TLS target early
  data is not attempted (requests are resent over 1-RTT). Plain HTTP proxy 407
  responses are returned
  as normal HTTP responses with status 407; only CONNECT non-2xx statuses are
  surfaced as `ClientError.Proxy(ProxyError.HttpStatus)`. The direct HTTP/1.1
  DoH path still opens a new TLS connection per query. DoH `Content-Encoding`
  gzip/deflate decoding is now covered by a dedicated loopback test. DoT
  connection reuse is available via `resolve_dot_reused` (loopback-tested);
  T119 adds PSK session resumption between the two DoT connections via
  `ResolverOptions.dot_resume` / `resolve_dot_resumed` (loopback-tested),
  while default resolution still opens a new TLS connection per query.
  HTTP/1.1 DoH still opens a new TLS connection per query (no connection reuse)
  but T119 adds PSK session resumption between the two connections via
  `ResolverOptions.doh_resume` (loopback-tested). DoQ fails over across
  endpoint addresses (explicit-address loopback-tested) and reuses one QUIC
  connection across A/AAAA queries, but still has no 0-RTT/resumption or retry
  tokens. The retry policy is opt-in (default `resolve_with` remains
  single-attempt) and retries only the same transport/endpoint with no
  cross-transport fallback. EDNS(0) OPT helpers remain manual; no DNSSEC/TSIG
  or external DNS interop tests.
- The caller timeout bounds connect, query exchange, and response reads, but
  the in-crate TLS handshake after TCP connect uses blocking record reads and
  is not individually bounded by the socket timeout; DoQ handshake polling is
  bounded by the shared deadline.
- Only loopback tests exist against the in-crate stacks; T135 adds loopback
  TLS 1.3/HTTP/1.1 interoperability against the local OpenSSL 3.6.3 CLI, but
  there are no external DoH/DoT/DoQ interoperability tests (for example against
  public resolvers or independent DNS/TLS/QUIC stacks). No external network
  tests were run.

## Implemented in T151

### Default certificate-issuer verification on product TLS paths
- `HttpClient.new` and `HttpClient.new_with_system_entropy` now build their
  default configuration from `client_config_with_platform_trust_store` /
  `client_config_with_platform_trust_store_and_system_entropy` (platform PEM
  trust bundle: `/etc/ssl/certs/ca-certificates.crt`,
  `/etc/pki/tls/certs/ca-bundle.crt`,
  `/etc/pki/ca-trust/extracted/pem/tls-ca-bundle.pem`, `/etc/ssl/cert.pem`,
  and Homebrew CA bundle paths, merged and deduplicated), verify the issuer
  chain/hostname/validity, and fail closed with a typed `ClientError.Tls`
  when no usable platform bundle exists. `HttpClient.verifies_issuers()`
  exposes read-only introspection; `ClientConfig.verifies_issuers()` reports
  whether the verifier is trust-anchor based.
- DNS resolver defaults (`resolve_with`, `resolve_with_options`,
  `resolve_doh*`, `resolve_dot*`, `resolve_doq`, `resolve_doq_addresses`,
  `resolve_with_retry`) use platform trust by default and propagate the
  `std.sys.Fs` capability; `resolve_doq_addresses_with_config` was added for
  explicit trust with explicit address lists. Explicit `resolve_with_config*`
  / `resolve_with_config_options` behavior is unchanged.
- Default HTTPS revocation fetch helpers (`x509_fetch_crl`,
  `x509_fetch_ocsp`, `x509_fetch_ocsp_verified`,
  `x509_fetch_revocation_plan`,
  `ServerConfig.refresh_client_auth_revocation_material_from_network`) use the
  platform-trusted `HttpClient` and propagate `std.sys.Fs`; the
  `_with_config` variants keep caller-supplied pinned/root/trust-provider
  configs.
- HTTPS proxy TLS verification continues to use `ProxySettings.tls_config`
  or `HttpClient.with_proxy_tls_config` when set, and otherwise falls back to
  the client configuration (platform trust for `HttpClient.new`).
- `ae-shell-headless` network loader and render resource-fetch capability rows
  now carry `std.sys.Fs`; the fuzz proxy target uses an explicit pinned config
  instead of the structural builder.
- Security regression tests (offline loopback only): default `HttpClient.new`
  rejects a loopback self-signed issuer with `ClientError.Tls` while an
  explicit pinned config succeeds; default DoT/DoH resolvers reject an
  untrusted self-signed issuer with `ResolveError.Tls` while pinned configs
  succeed; default CRL/OCSP revocation fetches over HTTPS reject an untrusted
  issuer while pinned `_with_config` succeeds; platform trust bundle loads a
  nonempty root set on macOS/Linux and missing bundles fail closed
  (`MemFs`); `PeerVerifier` default is `WebPki` (`verifies_issuers() == true`).

### Remaining gaps after T151
- Crypto/TLS/QUIC/DNS stacks remain unaudited and not production-ready.
- Platform trust reads standard OS PEM bundles only; there is no default
  macOS Keychain / Windows root-store / enterprise policy integration, and
  no certificate-transparency (CT/SCT), CRLite/CRLSets, ECH,
  client-certificate-URL, or user certificate-exception-store (interstitial
  bypass) parity with upstream NET-12/T80 yet.
- No external CT/OCSP/CRL/TLS interop suites beyond local loopback and the
  T135 OpenSSL 3.6.3 probes; `std.sys.Fs` is now required by product
  constructors and default resolver/revocation helpers (callers must hold or
  provide `std.sys.Fs`).

## Verification
- `blood check crates/ae-net`: clean
- `blood check` workspace: clean
- `blood test crates/ae-net` (uncached): 370 executed, 370 passed, 0 skipped
- T151 issuer-verification regression tests: 5 matching tests passed (default
  client self-signed rejection + pinned success; platform trust bundle load and
  missing-bundle fail-closed; default DNS untrusted DoT/DoH rejection; default
  HTTPS revocation untrusted issuer rejection + pinned success)
- `blood lint crates/ae-net`: 0 warnings, 0 errors (12 advice findings,
  unchanged baseline); `blood lint crates/ae-shell-headless`: 2 pre-existing
  `unwired_export` warnings; `blood lint fuzz`: 27 pre-existing
  `unwired_export` warnings
- `blood test` full workspace: 4578 passed, 0 failed, 5 skipped (cached 1533);
  `blood check` workspace: clean
- Offline `openssl x509` CLI parse of TLS fixtures: ok (OpenSSL 3.6.3)
- OpenSSL 3.6.3 loopback interop probes (T135, standalone outside repo):
  Blood client vs `openssl s_server` TLS 1.3/HTTP 1.1 handshake + pinned cert +
  `HTTP/1.0 200 ok`, wrong-pin rejection, TLS 1.2-only rejection
  (`TLS alert: protocol_version`); `openssl s_client` vs Blood server TLS 1.3
  (`Verify return code: 0 (ok)`, `TLS_AES_128_GCM_SHA256`,
  `rsa_pss_rsae_sha256`, ALPN `http/1.1`, `HTTP/1.1 200 OK`)
- `clang -std=c11 -Wall -Wextra -Werror -fsyntax-only crates/ae-net/keychain_bridge.c`: ok (macOS and `-U__APPLE__` stub branch)
- Standalone fixture copy outside repo (not committed): isolated keychain live store/update/load/delete + availability probe passed; `security list-keychains` unchanged

## Implemented in T172

T172 ports the feasible NET-12 completion/hardening surface into Blood
`crates/ae-net` with real implementations and 10 new tests (380 total).

- Typed TLS error classification: `CertErrorCode` + `TlsError.code` /
  `X509Error.code` (never substring-derived), `classify_tls_error`,
  `typed_tls_error`, stable `ERR_CERT_*` wire IDs, overridable/non-overridable
  categories, and `X509` verification sites tagging `WrongHost`,
  `Expired`/`NotYetValid`, `UntrustedRoot`, `Revoked`, `SelfSigned` mapping.
- Strong-crypto chain checks: `MIN_RSA_KEY_BITS = 2048`,
  `is_weak_signature_oid` (MD5/SHA-1), direct DER RSA modulus-bit inspection
  (`tls12_spki_rsa_key_bits`) that detects weak RSA-1024 keys, and
  `check_strong_crypto_chain` across leaf + intermediates, wired into product
  `tls_verify_peer` and `AuxServerCertVerifier` by default.
- Certificate Transparency: RFC 6962 SCT v1 `parse_sct_list`,
  `build_sct_signed_input`, `verify_certificate_transparency` with embedded
  precertificate TBS reconstruction (SCT extension removal, duplicate-SCT
  rejection), `x509_entry`/`precert_entry` ECDSA P-256 and RSA SHA-256
  signature verification, distinct-operator/time/lifetime thresholds, stale
  future timestamp rejection, and typed `CtError` outcomes.
- CRLite: `CrliteFilter.build/check/encode/decode` cascading Bloom filters,
  SHA-256 checksummed binary format with size bounds, `RevocationStatus`
  (`Valid`/`Revoked`/`NotCovered`), `CrlitePolicy` (`AllowNotCovered` /
  `RequireCovered`), and fail-closed verifier integration.
- Partition-isolated session/KX-hint store:
  `PartitionedClientSessionStore` bounded LRU KX hints + TLS session ticket
  cache, `AETLSTCK` v1 checksummed persistence with partition-tag mismatch
  rejection, atomic `0o600` saves via `std.sys.AtomicFile`, and
  `ClientConfig.with_partitioned_session_store`.
- Certificate exceptions: exact
  `(partition, host, port, leaf_sha256, error_code)` store with wildcard
  rejection, HSTS/non-overridable blocking, expiry pruning/revocation,
  checksummed encoding, atomic `0o600` save/load, and verifier exception
  gating.
- Certificate interstitial: blocking `CertificateInterstitial` model with
  strict HTML escaping, fingerprint hex, honest `allow_proceed` gating for
  HSTS/revoked/CT/weak/ECH failures, and `certificate_interstitial` helper for
  typed `TlsError`s.
- ECH: `SvcbRecord`/`ech_config_from_https_records` priority extraction,
  `EchPolicy` (`Disabled`/`Grease`/`Enable`), `EchStatus`,
  `verify_ech_accepted`, `validate_ech_policy`, strict `ECHConfigList` v18
  parsing (`parse_ech_config_list`), `EchConfig.is_supported`, and
  `TlsOptions`/`client_config_with_options` wiring.
- Client certificates: `ClientCertificate.from_pem`/`from_der` validation
  (RSA/ECDSA P-256/P-384/P-521/Ed25519 PKCS#8), `certified_key`,
  `OriginClientCertResolver` signature-scheme selection (`resolve`,
  `resolve_with_hints`, `supports_schemes`), and options wiring.
- Composite verifier: `AuxServerCertVerifier` (`verify_chain`,
  `verify_server_cert`, builders) enforcing strong crypto, CRLite, CT, and
  explicit exceptions on top of webpki roots; `TlsOptions` and
  `TlsPolicyState` with `client_config_with_options`.

### Remaining gaps after T172
- ECH HPKE ClientHelloInner encryption/decryption is not implemented in
  Blood's custom TLS 1.3 stack; `EchPolicy::Enable`/`Grease` are parsed,
  validated, carried in configuration, and acceptance-checked via
  `verify_ech_accepted(status, policy)`, but the wire handshake does not yet
  emit ECH extensions or confirm accept_confirmation.
- `PartitionedClientSessionStore` persists KX hints only (matching upstream's
  honest PSK-secret limit) and is attached to `ClientConfig`, but the custom
  Blood handshake's explicit `ClientConfig.with_session_ticket` path does not
  automatically consume/store tickets through it yet; partition-isolated
  KX-hint/ticket APIs and persistence are tested directly.
- Certificate exception and policy snapshots in `ClientConfig` are value
  snapshots (no shared interior mutability), so post-configuration grants must
  be passed to a new config/verifier instance.
- No CT log-list distribution fetch/update or Chrome-style log-list policy
  management; logs and CRLite filters are caller-supplied snapshots.
- No CRLSets (separate from CRLite), no certificate-authority URL fetching for
  client certs, no live keychain-backed exception storage.
- Crypto/TLS/QUIC/DNS stacks remain unaudited/non-production; TCP loopback and
  OpenSSL CLI probes remain the only external interop evidence.

### T172 verification
- `blood check crates/ae-net`: clean
- `blood test crates/ae-net` (uncached): 380 executed, 380 passed, 0 skipped
  (370 pre-existing + 10 T172 tests; 10 test blocks match upstream NET-12's
  10 integration/unit tests)
- `blood lint crates/ae-net`: 0 warnings, 0 errors (12 advice findings,
  unchanged baseline)
- `blood check` workspace: clean

## Implemented in T185 (NET-08 network privacy/state deltas)

T185 ports the feasible NET-08 network privacy/state surface from upstream
`80d9660b` into Blood `ae-net` with 28 new tests (408 total).

### Clear-Site-Data
- `ClearSiteData` (`parse`, `any`) parses exact case-sensitive quoted
  `"cache"`, `"cookies"`, `"storage"`, `"executionContexts"`, and `"*"`
  directives across all `Clear-Site-Data` fields; unquoted/unrecognized tokens
  are ignored.
- `is_potentially_trustworthy_host(secure, host)` gates enforcement on secure
  contexts (loopback `127.0.0.0/8`, `::1`, `localhost`, `*.localhost`, or any
  HTTPS origin). `HttpClient.fetch_once` honors `"cache"` via
  `HttpCache.clear_origin(storage_partition, scheme, host, port)` and
  `"cookies"` via `CookieStore.clear_origin(host)` (cookie clear still fires
  after `Set-Cookie` processing, matching upstream ordering).
- `SecurityOrigin.potentially_trustworthy` now also treats `file` and all
  loopback IPv4/IPv6 literals as potentially trustworthy.

### HSTS persistence and parsing
- RFC 6797 §6.1 strict directive parsing: case-insensitive token directives,
  quoted-string unescaping, duplicate-directive rejection, malformed
  `max-age`/valued `includeSubDomains` rejection, unknown-directive syntax
  validation, and `max-age=0` removal.
- RFC 6797 §8/§10 host canonicalization: IDNA (UTS #46 via
  `ae.url.domain_to_ascii`), ASCII lowercase, single trailing root-dot
  equivalence, label-by-label superdomain matching, and IP-literal rejection
  (IP hosts are never noted or matched).
- `HstsStore.entries/encode/decode/save_to_path/load_from_path`: `AEHS` v1
  SHA-256-checksummed binary format (bounded 4096 entries / 1 MiB), expired
  entry pruning on encode/decode, atomic `0o600` saves through the shared
  `std.sys.AtomicFile` helper (`tls12_write_atomic_private`), empty store on
  `NotFound`, and error on corruption. `HttpClient.save_hsts` /
  `HttpClient.load_hsts` expose explicit client persistence hooks.

### Cookies (RFC 6265bis policy and retrieval)
- `SameSite.Default` distinguishes missing/invalid SameSite from explicit
  `Lax` (last attribute wins; invalid final value yields `Default`).
- `CookiePolicy` (`lax_allowing_unsafe`, `lax_allowing_unsafe_seconds=120`,
  `third_party: ThirdPartyCookiePolicy`) and
  `samesite_allows_with_policy`: `SameSite=Default` cookies created within the
  120 s window allow top-level unsafe navigation (`Lax-allowing-unsafe`),
  while explicit `Lax` never does; policy can disable the window.
- Cookie replacement preserves the original `creation_unix` (RFC 6265bis §5.6
  step 23.3); `CookieStore` keys include `host_only`, so host-only and domain
  cookies cannot collide; partitioned (CHIPS) cookies are never stored when no
  partition key is supplied; unpartitioned cross-site cookies honor
  `ThirdPartyCookiePolicy.BlockUnpartitioned` while CHIPS partition matches
  still resolve; public-suffix `Domain` equal to the request host becomes
  host-only; retrieval host/domain matching is ASCII case-insensitive.
- Strict cookie-value quoting (matching DQUOTE pair only; stray quote is
  invalid) and strict `Max-Age` grammar (`[ "-" ] 1*DIGIT`, no `+`, overflow
  clamps to `i64::MAX`, `-0` expires); `default_path` requires an absolute
  `/`-prefixed request path; `CookieStore.clear_origin` supports
  Clear-Site-Data.

### HTTP cache, No-Vary-Search, code cache, ranges/206 partials
- `NoVarySearch` RFC 8941 dictionary parser (`key-order`, `params=?1/?0`,
  `params=("...")`, `params, except=("...")`), combined-header parsing,
  percent/plus query decoding, query order sorting, and base/query/fragment
  splitting; `uri_without_query_or_fragment`; `HttpCache.lookup` resolves
  both exact-URI and `No-Vary-Search`-equivalent stored variants within the
  same partition/method.
- `CodeCacheKind` (`JsBytecode`, `WasmModule`, `Other`) and
  `HttpCache.store_code_cache` / `lookup_code_cache` for `(kind, tag)` side
  entries attached to an existing HTTP cache entry (tag mismatch returns
  `None`, replacement/invalidation/clear-origin drop side entries, bounded to
  8 entries per URI / 64 MiB); preserved in cache snapshots.
- RFC 9110 byte-range module (`range.blood`): `parse_range_header`
  (`RangeSpec` int/suffix/other, overflow-safe decimal parsing, byte-unit
  rejection of `other-range`), `resolve_byte_ranges` (satisfiable clamping,
  suffix ranges, unsatisfiable, unsupported unit), `ContentRange.parse` /
  `byte_range` / `unsatisfied_byte_length`, `format_content_range`,
  `format_unsatisfied_range`, and `multipart/byteranges` serialize/parse with
  strict Content-Range/body-length validation.
- `is_partial_storable` / `partial_response_store_allowed` gate 206 storage
  (GET only, identity coding, no-store rejection, valid bytes Content-Range
  with known complete length); `is_storable` no longer stores 206/304/1xx as
  complete responses.
- `HttpCache.store_partial` stores 206 segments, merges overlapping ranges
  preferring newer bytes, coalesces adjacent segments, merges stored headers
  per upstream rules, requires identical strong validator (strong ETag or
  strong Last-Modified with `Date >= LM + 1`), supersedes differing validators,
  and promotes full coverage to a complete 200 entry (`Content-Length` set,
  `Content-Range` stripped, freshness recomputed). `partial_lookup` returns
  `PartialCacheView` (`covers`, `slice`, decision logic, Vary matching) and
  `partial_count`.
- `HttpClient.fetch_once` honors caller `Range` on cached complete entries
  (single-range 206 with `Content-Range`, multi-range 206 multipart,
  unsatisfiable 416 with `bytes */complete`), serves covered ranges from
  fresh stored partials without replaying them as 200, and stores storable
  206 responses from the network.
- Cache snapshots: `HttpCache.encode/decode/save_to_path/load_from_path`
  (`AECH` v1 SHA-256 checksummed snapshot covering entries, partials, and code
  cache; atomic `0o600` save; corrupt rejection; empty on missing) and
  explicit `HttpClient.save_cache` / `HttpClient.load_cache` hooks.

### T185 remaining gaps (honest)
- Persistent cache/HSTS are explicit snapshot save/load hooks
  (`HttpClient.save_cache/load_cache/save_hsts/load_hsts`); automatic
  load-on-construct/save-after-fetch (upstream `with_disk_cache`) is not wired
  because adding `std.sys.Fs` to `HttpClient.fetch` would change the effect
  signature of cross-crate callers outside this task's file scope.
- Upstream's per-entry two-tier disk cache (`cache_disk.rs`: 512 MiB disk LRU
  budget, separate hash-named entry files, capped disk index with
  checksum-verified rebuild after index corruption, corrupt-entry deletion,
  disk-only 304 promotion) and memory byte-budget LRU eviction
  (`DEFAULT_MAX_MEMORY_BYTES`) are not ported; Blood persists one atomic
  checksummed snapshot and remains unbounded in-memory.
- Background stale-while-revalidate refresh (`0f7594d35`) and full 304
  revalidation/freshening remain absent from the Blood client; code-cache
  survival across 304 is therefore not exercised (it is preserved across
  cache snapshot reload and dropped on replacement/invalidate/clear-origin).
- `Clear-Site-Data` `"storage"` and `"executionContexts"` are parsed and
  exposed via `ClearSiteData`, but ae-net only enforces cache+cookie clearing
  (storage/execution context clearing belongs to the storage/kernel layer);
  upstream clearing ordering also keeps the Clear-Site-Data response itself
  storable when cacheable, which Blood mirrors.
- No-Vary-Search matching is wired into complete-response `lookup` only (not
  partial sets or snapshot disk indexing); partial storage validates single
  byte `Content-Range` only (multipart 206 responses are not decomposed into
  partial segments).
- `samesite_allows_with_policy` adds one new `bool_param_flag` lint advice
  (API matches upstream bool parameters); all other advice is the pre-existing
  baseline.

### T185 verification
- `blood check crates/ae-net`: clean
- `blood test crates/ae-net` (uncached): 408 executed, 408 passed, 0 skipped
  (380 pre-existing + 28 new: 8 cookie policy/grammar, 4 HSTS/trustworthy/
  clear-site-data/persistence, 4 range/multipart, 8 cache NVS/code/partial/
  snapshot, 4 client Clear-Site-Data/range/206/persistence)
- `blood lint crates/ae-net`: 0 warnings, 0 errors (13 advice = 12 pre-existing
  baseline + 1 new `samesite_allows_with_policy` bool-parameter advice)
- `blood check` workspace: clean

## Implemented in T190 (network-core delta vs upstream `80d9660b`)

T190 ports the feasible upstream `ae-net` network-core changes from
`47e5ce48..80d9660b` into Blood `ae-net`, adding **28 tests** (436 total).
The Rust tree is untouched.

### DNS SVCB/HTTPS and resolver wire deltas (`bdc469c7b` subset)
- RFC 9460 SVCB/HTTPS record parsing: `RR_A`/`RR_AAAA`/`RR_SVCB`/`RR_HTTPS`,
  `SvcbRecord` methods `is_usable_service_mode`/`supports_h3`,
  `parse_svcb_rdata` (uncompressed TargetName, strict ascending SvcParamKeys,
  mandatory-key validation, alpn/port/ipv4hint/ech/ipv6hint parsing),
  `parse_response_full`/`DnsResponse` (`prefers_h3`, HTTPS/SVCB sorted by
  priority) and `decode_name` with compression loop/depth guards.
- Happy Eyeballs v3: `happy_eyeballs_v3_candidates` produces HTTPS ServiceMode
  `h3` candidates first with port override/ALPN/ECH, interleaving IPv6/IPv4
  and falling back to A/AAAA; timing constants
  `HAPPY_EYEBALLS_RESOLUTION_DELAY`/`HAPPY_EYEBALLS_ATTEMPT_DELAY`.
- Partition-isolated positive/negative `DnsCache` (`new`, `get`, `insert`,
  `insert_negative`, `len`, `is_empty`, `clear`) with TTL clamping, NXDOMAIN
  negative TTL, bounded FIFO eviction, and expired-entry cleanup.
- Existing Blood DoH/DoT/DoQ/EDNS/retry/resumption transports remain intact;
  upstream `validate_response_shape`/CSPRNG query IDs were already present.
- Ported upstream DNS tests: SVCB/HTTPS parse, key-order/compression target
  rejection, unknown-mandatory rejection, partition/TTL/NXDOMAIN cache.

### HTTP/2 protocol fixes (`899757f76`/`9451321ff`/`37146ff09`/`e07c5b1b3` core)
- RFC 9113 error constants and new errors `PushPromiseForbidden`,
  `GoAwayReceived`; `H2Connection.with_client_windows` (6 MiB stream / 15 MiB
  connection initial windows, SETTINGS_ENABLE_PUSH=0, connection
  WINDOW_UPDATE, dynamic auto-growth up to 32 MiB) plus
  `local_connection_window_target`/`local_stream_window_target`.
- Connection state: monotonic GOAWAY `last_stream_id`, `can_open_stream`,
  `active_stream_count`, `peer_max_concurrent_streams`,
  `has_received_peer_settings`, `send_ping`, `send_goaway`, `reset_stream`,
  `send_data_partial`, `send_priority_update` returning errors for stream 0.
- SETTINGS: ENABLE_PUSH validation, MAX_CONCURRENT_STREAMS, INITIAL_WINDOW_SIZE
  delta adjustment of existing streams (FLOW_CONTROL_ERROR > 2^31-1),
  MAX_FRAME_SIZE fixed to id 5, MAX_HEADER_LIST_SIZE advisory, CONNECT_PROTOCOL
  boolean validation, non-empty ACK rejection.
- Frame/stream validation: RST_STREAM/WINDOW_UPDATE on idle streams are
  connection errors, self-dependent PRIORITY/HEADERS rejected, PUSH_PROMISE
  forbidden, PRIORITY_UPDATE id 0 rejected, informational 1xx with END_STREAM
  rejected, non-monotonic peer stream ids rejected.
- Flow control: zero-length DATA END_STREAM allowed with non-positive window,
  connection window only debited after stream checks, `release_incoming_data`
  skips stream-level WINDOW_UPDATE on closed/half-closed-remote streams and
  auto-grows receive windows as data is consumed.
- Ported all 12 new upstream HTTP/2 unit tests plus a client-windows test.

### HTTP/3, HTTP/1.1, MIME, security
- H3: `H3Error::SettingsError` and `parse_h3_settings` enforcing RFC 9114
  §7.2.4 (reserved 0x2..0x5 ids, duplicates, boolean 0/1 values, unknown id
  extensibility); ported both upstream H3 tests (settings validation, QPACK
  static table ends).
- HTTP/1.1: header line limit now uses the section `max_header_bytes`
  (64 KiB default) instead of hard-coded 8192, for requests, responses, and
  trailers; ported large single-header test.
- MIME: `MimeType.groups()` in canonical MIME Sniffing §4.6 order and
  `image/png` self-minimization; added groups/PNG test.
- Security: CSP `'none'` ignored when other sources exist, `'self'` secure
  scheme-upgrade matching (http -> https/wss, non-default port and blob
  exclusion), CSP3 §6.8.3 fetch directive fallback chains
  (`worker-src`/`frame-src`/`*-src-elem`/`*-src-attr` and non-fallback
  base-uri/form-action/frame-ancestors), case-insensitive nonce/hash keyword
  parsing and CSP host grammar validation, and Fetch §2.2.2 CORS-safelisted
  header byte/value/MIME/range constraints. Ported all 5 previously missing
  upstream security tests.

### Client fetch behavior (`9451321ff`/`37146ff09`/`e07c5b1b3`)
- HTTP/2 response handling skips informational 1xx blocks, fails fast on
  stream reset and on GOAWAY with `stream_id > last_stream_id`, tracks GOAWAY
  to avoid repooling, and honors body-size limits.
- HTTP/2 uploads now use `H2Connection.with_client_windows`, send via
  `send_data_partial`, wait for peer WINDOW_UPDATE/SETTINGS_INITIAL_WINDOW_SIZE
  before sending the next slice, and batch `release_incoming_data` to a
  quarter-window (16 KiB .. 4 MiB) or completion.
- Retry: pooled idle EOF/transport failures retry idempotent requests once on
  a fresh connection; fresh connections retry once (rotating resolved
  addresses) for unprocessed GOAWAY/REFUSED_STREAM and idempotent EOF;
  retries respect the total deadline. `connect` now interleaves IPv6/IPv4
  candidates (Happy Eyeballs v2 order) and rotates by attempt offset.
- Ported client upstream tests: 1xx/GOAWAY/reset event processing, IPv6/IPv4
  address interleaving, and a 256 KiB plaintext loopback HTTP/2 upload that
  only completes after server WINDOW_UPDATE credit returns.

### T190 remaining gaps (honest)
- **Service reactor (XL, not ported):** upstream `crates/ae-net/src/service/**`
  (`NetworkService` single-reactor mio loop, `ReactorHandle`/`ReactorMsg`,
  async non-blocking resolver with coalescing and Happy Eyeballs v3 racing,
  HTTP/2 connection pool with SAN coalescing/421 retry/liveness PING/priority
  queueing, shared cookie loader, disk-cache reactor hooks) is ~8k Rust lines
  including tests and requires a polled/socket-adapter redesign in Blood.
  Blood has no `ae.net.service` module yet; `NetworkService`, `RequestDescriptor`,
  `LoadEvent`/`LoadCommand` credit backpressure, `PoolStats`, `ResolverStats`,
  `select_initial_transport`, and the 19 upstream service tests remain absent.
  The existing blocking `HttpClient` covers fetch, pool, H2 multiplex state, and
  proxies but does not expose the single-reactor API.
- **DNS resolver config surface:** Blood's resolver transport API is
  endpoint-string based (`resolve_with`/`resolve_with_options`/`resolve_with_config`)
  with existing DoH GET/POST/HTTP2/HTTP3, DoT reuse/resume, DoQ, EDNS,
  proxy, and retry support; upstream's `ResolverConfig`/`resolve_full`/
  `resolve_with_fallback` types and split-horizon fallback wiring plus async
  resolver/coalescing (in `service/resolver.rs`) are not exposed with the
  Rust signatures. SVCB/HTTPS parse/candidate/cache primitives are available.
- **Client tests/behavior still short of upstream:** pooled-idle-EOF retry has
  implementation coverage only through eligibility helpers (no dedicated
  loopback server race test); the 1 MiB/100 MiB TLS H2 upload/download tests,
  background stale-while-revalidate/range-revalidation/multipart-partial
  client tests, and T185 cache/disk gaps (two-tier disk cache, memory LRU byte
  budget, automatic cache/HSTS persistence hooks, 304 freshening/disk-only
  entry) remain unported. H2 pool SAN coalescing/421/liveness/priority queue
  are part of the absent service module.
- **How to close service gaps:** implement a polled/queue adapter owning
  `ConnectionPool`/`H2Connection`/`HttpClient` with explicit `LoadId`,
  credit backpressure (`DEFAULT_INITIAL_CREDIT`), cancel/priority commands and
  a non-blocking resolver queue; this is a multi-task XL effort.

### T190 verification
- `blood check crates/ae-net`: clean
- `blood test crates/ae-net` (uncached): 436 executed, 436 passed, 0 skipped
  (408 pre-existing + 28 new: 4 DNS SVCB/cache, 12 H2, 2 H3, 1 HTTP/1.1,
  1 MIME, 5 security, 3 client)
- `blood lint crates/ae-net`: 0 warnings, 0 errors, 13 advice (unchanged
  baseline)
- `blood check` workspace: clean
- Upstream Rust comparison at `80d9660b`: 296 `#[test]` in `src/*.rs` plus 11
  integration tests (`tests/tls_completeness.rs` 6, `tests/mime_types.rs` 5);
  Blood has 436 test blocks (includes extra loopback/T100/T172/T185/T190
  coverage). T190 ported the upstream test names for its new DNS/H2/H3/HTTP1/
  MIME/security/client behavior; remaining upstream test gaps are the service
  module and the client/cache tests listed above.


## T258 portable client/session updates

- `ClientConfig` pinned-verifier configuration is now storable/portable instead
  of carrying a function pointer: `PeerVerifier` uses `PinnedCert(Vec<u8>)` /
  `PinnedReject`; `client_config_with_pinned_cert` and
  `client_config_with_rejecting_verifier` replace the callback form (all
  in-tree tests and `fuzz/net_proxy_decode.blood` updated). This lets
  `HttpClient` live in a shared `std.sync.Mutex` behind `NetworkProfile`.
- `HttpClient` now tracks successful TCP+TLS transport dials
  (`HttpClient.tls_handshakes_opened`) and exposes
  `HttpClient.close_idle_connections`; `CookieStore.merge_from` merges shared
  cookie jars, and `HttpClient.reputation` stores a portable
  `Option<ReputationVerdict>` instead of a function pointer.
- `blood test crates/ae-net --timeout 180`: 489 passed, 0 failed, 0 skipped.


## T260 per-hop fetch timing hooks

- `FetchResponse.timing: FetchTiming` exposes ordered measured
  `FetchTimingEntry` rows (`Dns`, `Connect`, `Tls`, `Request`,
  `ResponseHeaders`, `ResponseBody`) recorded from real monotonic clock
  readings in `HttpClient` (literal/DNS resolution, each TCP connect attempt,
  TLS/proxy/nested TLS handshakes, HTTP/1.1 request write, response headers/
  body reads, H2 request/response passes, H3 resolution/TLS). Cache hits and
  untouched stages produce no entries; durations are recorded per operation
  with no fabricated spans.
- Focused coverage: `client fetch timing records real dns connect request and
  response stages` (loopback HTTP, cache hit empty timing) and the existing
  TLS loopback fixtures now assert Dns/Connect/Tls/Request/Response timings.
- **Tests**: `blood test crates/ae-net --timeout 180` -> 490 passed, 0 failed,
  0 skipped. `blood check` clean. Rust comparison: upstream ae-net at
  80d9660b has 296 unit/integration tests; Blood retains 490 including
  pre-existing loopback/security/cache/service coverage.
- **Exact remaining timing gaps**: HTTP/3 request/response header-vs-body timing
  is not split because `h3_client_connection_request` performs send and
  response receive in one call (Dns/Tls are measured); HTTP/2 body timing
  covers the first-to-complete response interval after headers rather than
  each DATA frame; timing metadata is per-response (redirect hops accumulate
  in the final response) and is not persisted to cache entries.
