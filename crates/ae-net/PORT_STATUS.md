# ae-net Blood port status (T30b + T76 + T81)

This edition keeps the 196 pre-existing tests passing, retains T76's 227
tests, and now runs **240 tests** (240 passed in `blood test crates/ae-net`).
It materially closes TLS resumption/0-RTT, client-certificate, X.509
revocation/trust-loader, and QUIC state-machine gaps versus the Rust crate
while remaining an unaudited, non-production implementation.

> **Security warning:** Blood's `std.crypto`, `ae.storage.crypto`, and this TLS
> and QUIC stack are early, **unaudited**, and not ready for production. Do not
> treat this implementation as providing production-grade transport security.
> Native OS keychain APIs are not accessed; platform trust loading reads
> standard distribution PEM bundles behind a testable provider abstraction.
> Default `client_config` still performs only structural certificate checks,
> not trust-anchor authentication. The TLS and QUIC implementations are not
> interoperability-tested against external stacks.

## Implemented in T81 (in addition to T76/earlier work)

### TLS live resumption, PSK, 0-RTT, and client certificates
- `TlsSessionTicket` and stateful `TlsTicketStore`; `ServerConfig.with_session_tickets(lifetime,
  max_early_data_size)`; server `server_with_tickets(...)`; server issues
  `NewSessionTicket` messages after the handshake (including the `early_data`
  extension carrying `max_early_data_size`) and client processes them post-
  handshake into stored tickets.
- Client offers a stored ticket via `ClientConfig.with_session_ticket`,
  computes the RFC 8446 §4.2.11 PSK binder over the truncated ClientHello,
  and offers `early_data` when the ticket allows 0-RTT. Server validates
  ticket freshness/suite/ALPN and the binder in constant time, selects PSK in
  ServerHello, skips Certificate/CertificateVerify, derives PSK-based
  handshake secrets (`tls13_handshake_secrets_psk_suite`), accepts
  `early_data` into EncryptedExtensions, and derives matching client early
  traffic secrets. Unknown, expired, or tampered tickets fall back to a full
  certificate handshake.
- Client authentication: `ServerConfig.with_client_auth(roots)` /
  `with_optional_client_auth(roots)` send CertificateRequest and verify the
  client Certificate/CertificateVerify chain with clientAuth EKU via
  `x509_verify_client_certificate`. `ClientConfig.with_client_certificate`
  sends Certificate/CertificateVerify/Finished in the correct order. The
  non-random `std.sys.Random`-free client path signs Ed25519 client certs;
  RSA-PSS/ECDSA client-certificate signing requires the Random capability and
  is not wired into `HttpClient.fetch` (which keeps its capability row).
- P-521 server CertificateVerify signing/verification (`ecdsa_secp521r1_sha512`,
  66-byte DER↔raw conversion, `TLS_GROUP_SECP521R1` SPKI recognition) with new
  P-521 fixture tests.

### X.509 trust loaders and revocation
- `x509_pem_decode_blocks` / `x509_parse_pem_certificates` production PEM
  parsing; `RootCertStore.from_der`/`from_pem`/`add_der`/`add_pem`;
  `client_config_with_pem_roots`; `TrustStoreProvider` +
  `client_config_with_trust_provider`; `platform_trust_store_roots` /
  `client_config_with_platform_trust_store` reading standard OS PEM bundles
  (`/etc/ssl/certs/ca-certificates.crt`, `/etc/pki/tls/certs/ca-bundle.crt`,
  `/etc/ssl/cert.pem`) with fail-closed behavior.
- DER CRL parser (`x509_parse_crl`) and OCSP response parser
  (`x509_parse_ocsp_response`) supporting OCSP BasicResponse SingleResponse
  CertID/status (good/revoked/unknown) with SHA-1/SHA-256/SHA-384/SHA-512
  CertID hashes. CRL signature, issuer, validity window, serial matching, and
  OCSP CertID/freshness/status checks are exposed; `X509RevocationMaterial`
  and `x509_verify_server_certificate_with_revocation` integrate CRL/OCSP
  material into chain verification alongside the existing callback/serial
  hooks.
- Intermediate CA name-constraint enforcement: a CA's constraints are now
  checked against subordinate intermediate certificates' subjectAltName
  DNS/IP entries as well as the leaf (`x509_name_constraints_permit_subject`).

### QUIC state-machine improvements
- Stream-count limits: configurable `peer_*`/`local_*` bidi/uni limits
  (`QuicConnection.with_stream_limits`), enforcement in `open_bi`/`open_uni`,
  incoming STREAM/RESET_STREAM stream-limit errors, and `MAX_STREAMS` updates
  (rejecting decreases).
- RESET_STREAM/STOP_SENDING semantics: `stream_stop_sending`, local/remote
  reset codes, final-size consistency checks, STOP_SENDING triggers a queued
  RESET_STREAM with the received error code, and reset streams reject reads/
  writes.
- Path validation basics: `initiate_path_validation` queues PATH_CHALLENGE,
  matching PATH_RESPONSE switches `remote()`/`validated_remote()` and records
  a consumable validation result; PATH_CHALLENGE replies with PATH_RESPONSE.
- Anti-amplification: received/sent byte accounting; unvalidated servers are
  limited to 3x received bytes in flush, lifted by Retry/NEW_TOKEN validation
  or handshake completion. Per-space discard drops Initial/Handshake state
  after handshake confirmation (late packets in discarded spaces are ignored).
- NEW_TOKEN: issue (`quic_new_token_issue`, `QuicConnection.issue_new_token`),
  receive/storage (`take_new_tokens`), versioned validation
  (`quic_new_token_validate`), Initial token reuse (`with_initial_token`), and
  server-endpoint acceptance without Retry when a valid NEW_TOKEN is supplied.
- Stateless reset: `quic_build_stateless_reset` / `quic_is_stateless_reset`
  with constant-time token checks; connections detect peer reset tokens from
  NEW_CONNECTION_ID or explicit registration and close; server endpoint emits
  a stateless reset for unknown short-header CIDs.
- Multi-CID server endpoint dispatch: existing connections are matched by
  local CID (long-header DCID or short-header prefix) before remote fallback,
  allowing colocated/migrated addresses to route correctly; NEW_CONNECTION_ID
  reset tokens are tracked.
- Automatic 1-RTT key-phase rotation policy (`with_key_phase_limit`, default
  1000 packets; `rotate_keys`, `key_phase`) with receiver flip handling.
- RFC 9002 additions: persistent-congestion detection on ACK/timeout resets
  congestion state, ECN CE increases drive congestion-event window reduction
  in ACK_ECN, and timeout persistent events are counted/exposed.

### HTTP/3 over protected QUIC
- New `h3_protected.blood` wires RFC 9114 frames and RFC 9204 static-mode
  QPACK over protected QUIC streams: client control/QPACK stream setup,
  SETTINGS validation on the server, request/response encode/decode with
  pseudo-header extraction, DATA framing, and stream FIN handling.
- Loopback test drives a full TLS 1.3-over-QUIC handshake, opens HTTP/3
  streams, sends a POST and a GET request, asserts QPACK headers/body and
  that request path bytes are not present in plaintext on the protected 1-RTT
  wire. The legacy in-memory `QuicDriver.connect` / `LoopbackPair.pump`
  path remains for existing tests.

### WPT-like rows
- Expanded the tracked `fetch/api/redirect/redirect-method.any.js` rows in
  `wpt_fetch_rows.blood` from 3 to all 4 methods (including `TESTING`), adding
  5 more status/method rows (20 total in that group).

## Remaining gaps (honest list)

### TLS/X.509
- Live resumption is implemented in the handshake state machine and loopback
  tests; `ServerConnection`/`ClientConnection` TCP wrappers do not yet expose
  ticket store extraction/injection for multi-connection live resumption.
- No QUIC 0-RTT packet transmission; TLS-level 0-RTT early-data secret and
  acceptance are tested via TLS record keys, and QuicConnection does not send
  or process 0-RTT packets.
- Client-certificate signing on the `std.sys.Random`-free path supports
  Ed25519 only; RSA-PSS/ECDSA client certs would require propagating Random
  through the client capability row (not done to keep `HttpClient.fetch`'s
  row unchanged).
- No native platform keychain access (no FFI); only standard PEM bundle paths
  and the `TrustStoreProvider` abstraction. Server-side client-auth revocation
  material hooks are not exposed on `ServerConfig` (uses default verify
  options); client-side verification supports `X509RevocationMaterial`.
- OCSP responses are parsed and status/CertID/freshness checked, but OCSP
  responder signatures are not cryptographically verified. CRL/OCSP tests use
  generated fixtures; IDNA/punycode remains absent; timestamps still validate
  field ranges rather than exact calendar-day bounds.
- RSA-PSS certificate params still require explicit hash + matching MGF1; no
  rsaPSS SPKI OID; no client certificate EKU policy options beyond clientAuth.
- Key material in `Vec<u8>` is not automatically zeroized on drop (Blood has
  no destructors); `TlsTrafficKeys.zeroize` is explicit. Crypto remains
  unaudited.

### QUIC
- Still a compact protected state machine rather than full RFC 9000/9001/9002:
  no 0-RTT packets, no peer address migration on the server side (client path
  validation switches remote after PATH_RESPONSE; endpoint routes by CID but
  does not emit PATH_CHALLENGE for a changed source address), no ECN outgoing
  codepoint marking, no full anti-amplification per-path accounting, no
  retransmission of frame-level pending data beyond stored packet payloads,
  no complete stream priority/STOP_SENDING receive-drain control, no
  MAX_STREAMS proactive granting notifications, no complete CID retirement/
  active-limit rotation on endpoint, and no interop tests against external
  QUIC stacks.
- HTTP/3 protected adapter (`h3_protected.blood`) is request/response
  focused: no server push, GOAWAY, cancellation, dynamic QPACK, or
  `HttpClient` integration; legacy in-memory HTTP/3 path still exists.

## Verification
- `blood check crates/ae-net`: clean
- `blood test crates/ae-net`: 240 listed, 240 passed, 0 failed/skipped/refused
- `blood check` workspace: clean (see commit verification)
