# ae-net Blood port status (T30b + T76 + T81 + T85)

This edition keeps the pre-existing tests passing, retains T76/T81 coverage,
and now runs **254 tests** (254 passed in `blood test crates/ae-net`). T85
materially closes live TLS resumption plumbing, OCSP responder verification,
IDNA/validity/RSA-PSS details, QUIC 0-RTT/ECN/path/migration/CID gaps, and
HTTP/3 control/push/dynamic-QPACK gaps while remaining an unaudited,
non-production implementation.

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

## Remaining gaps (honest list)

### TLS/X.509
- No native platform keychain access (no FFI); only PEM bundle paths and
  `TrustStoreProvider`. Server-side client-auth revocation material hooks are
  not exposed on `ServerConfig`.
- ECDSA client-certificate signing still requires `std.sys.Random` and is not
  wired through the Random-free `HttpClient.fetch` path (Ed25519 and seeded
  RSA-PSS are). Seeded RSA-PSS uses caller entropy-seed derivation, unaudited.
- TCP wrappers do not emit 0-RTT application records before handshake
  completion (TLS early_data negotiation is exposed on connections).
- CRL/OCSP/PSS fixtures are generated locally; no external interop tests.

### QUIC
- Still a compact protected state machine rather than full RFC 9000/9001/9002:
  retransmission requeues stored non-ACK frame payloads rather than a full
  frame-level metadata/priority retransmission ledger; transport-parameter
  negotiation of stream/CID limits is still explicit API configuration;
  no external interop tests against independent QUIC stacks.
- 0-RTT rejection fallback does not yet resend client stream data as 1-RTT
  after server rejection.

### HTTP/3
- Protected HTTP/3 adapter still lacks `HttpClient` integration (fetch remains
  HTTP/1.1 and HTTP/2 over TCP/TLS); no full independent stream state machines,
  push cancellation, or legacy in-memory HTTP/3 removal.
- QPACK dynamic integration is functional and tested in both request and
  response directions but lacks capacity/blocked-stream backpressure controls.

## Verification
- `blood check crates/ae-net`: clean
- `blood test crates/ae-net`: 254 listed, 254 passed
- `blood check` workspace: clean
