# ae-net Blood port status (T30b + T76 + T81 + T85 + T89 + T92)

This edition keeps the pre-existing tests passing, retains T76/T81/T85/T89
coverage, and now runs **273 tests** (273 passed in `blood test crates/ae-net`).
T92 adds Alt-Svc discovery with automatic HTTP/3 upgrade/fallback, dynamic
QPACK and server-push consumption on the `HttpClient` HTTP/3 path, RFC 9002
priority-weighted QUIC loss-ledger/PTO refinements with transport-parameter
negotiation helpers, deterministic seeded ECDSA P-521 client signing, TCP client
0-RTT early application data with accepted/rejected server paths, RSA-PSS SPKI
parameter-restriction enforcement, and revocation material refresh helpers,
while remaining an unaudited, non-production implementation.

> **Security warning:** Blood's `std.crypto`, `ae.storage.crypto`, and this TLS
> and QUIC stack are early, **unaudited**, and not ready for production. Do not
> treat this implementation as providing production-grade transport security.
> Native OS keychain APIs are not accessed; platform trust loading reads
> standard distribution PEM bundles behind a testable provider abstraction.
> Default `client_config` still performs only structural certificate checks,
> not trust-anchor authentication. The TLS and QUIC implementations are not
> interoperability-tested against external stacks.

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

## Remaining gaps (honest list)

### TLS/X.509
- No native platform keychain access (no FFI); only PEM bundle paths and
  `TrustStoreProvider`.
- `ServerConfig` revocation stays snapshot-based with refresh helpers; there is
  no arbitrary function-pointer callback hook (function types are not
  `Portable` in Blood and would break threaded `ServerConfig` tests) and no live
  OCSP/CRL network fetcher.
- Seeded deterministic ECDSA now covers P-256/P-384/P-521; the custom BigInt
  deterministic ECDSA and seeded RSA-PSS derivations are unaudited.
- TCP `ClientConnection.complete_io_with_early_data` emits 0-RTT application
  records, but the HTTP client stack does not yet automatically attach early
  data to resumption requests; server rejection skip is bounded to 16 records /
  64 KiB rather than the full ticket-advertised allowance.
- CRL/OCSP/PSS/ECDSA fixtures are generated locally; there are no external
  TLS interop tests against OpenSSL/BoringSSL/etc.

### QUIC
- Still a compact protected state machine rather than full RFC 9000/9001/9002:
  the ledger now orders retransmissions by per-frame priority/epoch and applies
  packet-threshold/PTO refinements, but frame packing/multiplexing remains
  simplified and congestion recovery is advisory/simple.
- Transport parameter encode/decode/negotiation helpers and connection apply
  exist, but the protected QUIC handshake does not yet automatically exchange
  transport parameters in the TLS extension; callers still configure/apply
  negotiated limits explicitly.
- No external interop tests against independent QUIC stacks; no interop
  tooling is assumed available offline.

### HTTP/3
- Alt-Svc auto-upgrade/fallback and dynamic QPACK are implemented on the
  `HttpClient` path; HTTP/3 still requires a client entropy seed and remains
  opt-in for forcing via `with_http3(true)` (automatic discovery uses Alt-Svc
  entries and is on by default unless disabled with `without_alt_svc()`).
- Dynamic QPACK implements blocked-stream parking/retry and capacity backpressure
  for the integrated client path, but encoder dynamic insert acknowledgment
  heuristics remain compact (no full RFC 9204 blocked-stream drain scheduler or
  dynamic-table size tuning beyond SETTINGS/literal fallback).
- Server push can be consumed via `take_h3_pushes`/`poll_h3_pushes` and dynamic
  push streams, but automatic push handling for HTTP cache population and
  push-policy cancellation heuristics are not implemented.
- Legacy static H3 helpers remain in-tree (documented as static-mode/codec
  compatibility building blocks used by direct tests and static loopback test
  servers); no external HTTP/3 interop tests.

## Verification
- `blood check crates/ae-net`: clean
- `blood test crates/ae-net`: 273 listed, 273 passed
- `blood check` workspace: clean
