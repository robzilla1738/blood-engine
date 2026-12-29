# ae-net Blood port status (T30b + T76)

This edition keeps the 196 pre-existing tests passing and now runs **227
tests** (227 passed in `blood test crates/ae-net`). It materially closes the
TLS, X.509, and QUIC wire/state-machine gaps versus the Rust crate while
remaining an unaudited, non-production implementation.

> **Security warning:** Blood's `std.crypto`, `ae.storage.crypto`, and this TLS
> and QUIC stack are early, **unaudited**, and not ready for production. Do not
> treat this implementation as providing production-grade transport security.
> No platform trust store loader exists; default `client_config` performs only
> structural certificate checks, not trust-anchor authentication. The TLS and
> QUIC implementations are not interoperability-tested against external stacks.

## Implemented in this pass (T76) and retained earlier work

### Standard TLS 1.3 wire messages and extensions (`tls_messages.blood`)
- Real RFC 8446 handshake message codecs with strict bounds checking for
  ClientHello, ServerHello/HelloRetryRequest, EncryptedExtensions,
  CertificateRequest, Certificate, CertificateVerify, Finished,
  NewSessionTicket, KeyUpdate, and synthetic `message_hash`.
- Extension codecs/negotiators for supported_versions, key_share
  (X25519/P-256/P-384 entries), supported_groups, signature_algorithms, ALPN,
  SNI, psk_key_exchange_modes, cookie, early_data, pre_shared_key (identities +
  binders), and QUIC transport parameters.
- Wire-format tests against RFC 8448 simple 1-RTT and HelloRetryRequest traces:
  byte-exact ClientHello/ServerHello/HRR/EE/Certificate/CertificateVerify/
  Finished decode and round-trip re-encode, transcript hashes, handshake/app
  traffic secrets, server/client Finished, resumption master secret and
  resumption PSK, plus malformed-input rejection tests.
- Extension and quic transport-parameter round-trip tests.

### TLS 1.3 key schedule and cipher suites (`tls_crypto.blood`)
- Suite-parametric HKDF/HMAC/hash key schedule for
  `TLS_AES_128_GCM_SHA256`, `TLS_AES_256_GCM_SHA384`, and
  `TLS_CHACHA20_POLY1305_SHA256` (early/handshake/master secrets, traffic
  secrets, key/IV/Finished derivation, KeyUpdate, Finished verify_data).
- PSK/resumption/0-RTT primitives: early secret with PSK, resumption master
  secret, resumption PSK (`"resumption"`), client early traffic secret, early
  exporter master secret, resumption/external binder keys, and PSK binder
  verify_data, with independent Python/HMAC reference vectors.
- Record protection for AES-128-GCM, AES-256-GCM (SHA-384) and
  ChaCha20-Poly1305 with suite-specific key/IV derivation, sequence numbers,
  inner content type, padding strip, tamper/replay rejection, independent
  record vectors, key update, close_notify, alert mapping, and explicit
  `TlsTrafficKeys.zeroize`.

### TLS 1.3 handshake state machine and TCP integration (`tls_handshake.blood`, `tls.blood`)
- Client/server state machine driving standard wire messages with
  X25519/P-256/P-384 key agreement (client ephemeral keys derived
  deterministically from configured entropy; P-256/P-384 generated from
  deterministic scalar material without requiring `std.sys.Random` on the
  client path), HelloRetryRequest transcript replacement (`message_hash`), and
  extension negotiation (versions, key_share, groups, signature schemes, ALPN,
  SNI).
- Server CertificateVerify signing with PKCS#8 RSA keys (RSA-PSS SHA-256/
  384/512), ECDSA P-256/P-384 (DER ECDSA signatures), and Ed25519. Client
  CertificateVerify verification dispatches against the leaf X.509 SPKI for
  all four families.
- Live TCP `ClientConnection.complete_io`/`ServerConnection.complete_io` now
  speak standard TLS 1.3 records: plaintext handshake records + compatibility
  CCS, encrypted handshake flight under handshake keys, Finished exchange,
  application traffic keys with the negotiated suite, and best-effort fatal
  alerts. Client verifies chain/hostname/time via configured verifier modes;
  server verification keeps explicit roots/pinning semantics.
- Live loopback HTTP/1.1 and HTTP/2 tests now exercise the wire handshake and
  include RSA, Ed25519, and ECDSA P-256 server keys.
- State-machine tests cover RSA/HRR, AES-256-GCM/SHA-384, ChaCha20,
  ECDSA P-256/P-384/Ed25519 server keys, mismatched cert/key rejection, wrong
  hostname rejection, and system-entropy helper seeding.

### X.509 validation (`x509.blood`)
- Retains DER parsing, SAN/hostname matching, validity, BasicConstraints/
  KeyUsage/pathLen, AKI/SKI, and chain verification.
- Added ExtendedKeyUsage (serverAuth/anyEKU required when EKU present),
  NameConstraints (permitted/excluded dNSName and iPAddress subtrees; applied
  to leaf names), and RSA-PSS certificate signature verification (params
  parser for SHA-256/384/512 + MGF1 + salt length).
- Added ECDSA P-384/P-521 SHA-384/SHA-512 chain signature verification and
  Ed25519 chain signatures; generic ECDSA DER↔raw `r||s` converters for
  32/48-byte components.
- Added `X509VerifyOptions` with explicit revoked `(issuer_der, serial)` list
  and a revocation callback hook.
- New fixtures/tests cover P-384, Ed25519, RSA-PSS chains, EKU rejection and
  opt-out, DNS name constraints permitted/excluded, IP name constraints
  permitted/excluded, revocation list and callback, and DER conversion.

### System entropy helpers (`tls.blood`, `client.blood`)
- `ClientConfig.with_system_entropy`, `client_config_with_system_entropy`,
  `HttpClient.new_with_system_entropy`, and `HttpClient.with_system_entropy`
  draw OS CSPRNG entropy while keeping `HttpClient.fetch`'s capability row
  unchanged (no edits needed outside `ae-net`). `HttpClient.new` itself still
  builds a structural-only, unseeded config; embedders should use the helper
  or `with_entropy_seed` for HTTPS.

### QUIC packet protection, headers, frames, and state (`quic_protection.blood`, `quic_state.blood`, `quic_recovery.blood`, `quic_udp.blood`, `quic.blood`)
- Retains RFC 9001 Initial key vector, AES-128/256-GCM/ChaCha20-Poly1305 AEAD,
  AES/ChaCha20 header protection, packet number encoding/decoding, Retry
  integrity tag, varints, and frame round-trips.
- Added generic long-header builders/parsers for Initial/Handshake/0-RTT
  (token only for Initial), short-header 1-RTT builder/parser with key
  phase/spin, unprotected packet type/key-phase metadata, coalesced datagram
  split/join, Version Negotiation build/parse, Retry packet parser, and
  stateless HMAC-SHA256 Retry token issue/validate (ODCID + client address +
  TTL binding, constant-time tag comparison).
- Added `QuicKeyPhaseState` with send rotation, receive rotation on key-phase
  flip, previous-key fallback for reordered old-phase packets, and tamper
  rejection.
- Added extended frames: ACK_ECN, RESET_STREAM, STOP_SENDING, NEW_TOKEN,
  MAX_STREAM_DATA, MAX_STREAMS (bidi/uni), STREAM_DATA_BLOCKED, STREAMS_BLOCKED,
  DATA_BLOCKED, NEW_CONNECTION_ID, RETIRE_CONNECTION_ID, DATAGRAM (with/without
  length), and explicit STREAM OFF/LEN/FIN variant encoder; CRYPTO stream
  reassembly with out-of-order/overlap trimming.
- Added `QuicConnection` protected state machine: TLS 1.3 handshake over QUIC
  CRYPTO frames in Initial/Handshake packets, packet protection per level,
  handshake secret → Handshake keys, app secret → 1-RTT key-phase keys,
  ACK generation/processing, timeout retransmission of lost CRYPTO/frames,
  HANDSHAKE_DONE, bidirectional/unidirectional stream open/accept/read/write/
  finish/reset, STREAM reassembly, connection/stream flow control with
  MAX_DATA/MAX_STREAM_DATA updates, PATH_CHALLENGE response, NEW/RETIRE
  CONNECTION_ID handling, CONNECTION_CLOSE, DATAGRAM capture, and
  Version Negotiation capture.
- Added `QuicServerEndpoint` with Retry token issuance/validation, Version
  Negotiation responses, per-remote connection tracking, and UDP serve helper.
- Added congestion control (slow start/congestion avoidance/loss/timeout),
  connection and per-stream flow control, CID issuance/retirement manager, and
  loss recovery (ACK ranges, RTT/RTO, PTO deadline, loss detection, PTO
  retransmit payload) in `quic_recovery.blood`.
- Added UDP transport adapter (`quic_udp.blood`) using `std.sys.Net` datagram
  sockets: bind loopback, local port, nonblocking toggle, send/recv, send all
  transmits, poll client/server connection, server-endpoint serve-one.
- Wired protected mode into `QuicDriver`: `connect_protected`,
  `from_protected`, protected `handle_datagram`/`take_transmits`, delegated
  stream open/accept/read/write/finish/connectivity, `udp_send`,
  `udp_poll_client`, `udp_poll_server`; default `connect`/`LoopbackPair` remain
  the in-memory continuous-simulation API used by existing tests.
- Tests cover long/short headers, coalescing, VN, Retry tokens, key phase,
  extended frames, all 8 STREAM variants, CRYPTO reassembly, recovery/CC/flow/
  CID state, protected handshake/stream exchange, HRR with AES-256+Ed25519,
  server Retry + Version Negotiation, timeout retransmission, and real UDP
  loopback handshakes/streams for both driver and server endpoint.

### Dependency note
- `crates/ae-net/package.blood` depends on workspace `ae-storage` for
  RSA/ECDSA/PSS/Ed25519 primitives and X.509 SPKI helpers. No external package
  or FFI was added; no crates outside `ae-net` were edited.

## Remaining gaps (honest list)

### TLS handshake/protocol
- PSK/resumption and 0-RTT are implemented only as key-schedule primitives,
  binder computation, and message/extension codecs with tests. Live resumption
  (ticket storage, server PSK selection/binder verification, PSK handshake
  skipping Certificate/Verify), early-data transmission/acceptance, and
  `NewSessionTicket` issuance on a live connection are **not** wired.
- No client certificates: `CertificateRequest`/client Certificate/
  CertificateVerify codecs exist, but the state machine never requests or
  verifies client auth.
- No platform trust store or PEM root loader; roots are explicit DER supplied
  by the embedder. Default `client_config` remains structural-only.
- `HttpClient.new` does not auto-draw OS entropy; embedders must use
  `HttpClient.new_with_system_entropy`, `with_system_entropy`, or
  `with_entropy_seed` (documented helpers). `ClientConnection.complete_io`
  fails closed without a seed.
- Certificate validation limitations: not all alternative chain paths are
  searched; name constraints are applied to leaf DNS/IP names but not
  intermediate CA subject names, email/URI/DirectoryName constraints, or
  policy constraints; OCSP/CRL DER parsing is absent (explicit revoked list
  and callback hook only); IDNA/punycode is not implemented; P-521 chain
  signatures are supported by the generic verifier but TLS CertificateVerify
  supports RSA-PSS (rsaEncryption SPKI), ECDSA P-256/P-384, and Ed25519 only;
  RSA-PSS certificate params require explicit hash + matching MGF1 hash (no
  SHA-1 defaults and no rsaPSS SPKI OID); timestamps validate field ranges but
  not exact calendar-day bounds.
- Key material in `Vec<u8>` is not automatically zeroized on drop (Blood has
  no destructors); `TlsTrafficKeys.zeroize` is available for explicit use.
- Alert/error paths are defensive but not exhaustively state-tested against
  every malformed handshake ordering; crypto remains unaudited.

### QUIC
- `QuicConnection` is a compact protected state machine, not a complete
  production QUIC/RFC 9000 implementation: no 0-RTT packets/early data, no
  connection migration or full path validation (PATH_CHALLENGE/RESPONSE frames
  are handled minimally), no stateless reset packet emission/verification (CID
  reset tokens are tracked but not used to emit/reset statelessly), no
  NEW_TOKEN storage/reuse, no ECN congestion feedback (ACK_ECN is parsed),
  basic ACK generation only, per-connection single remote address, and simple
  server CID/Retry matching (no multi-CID dispatch table).
- Loss recovery implements basic ACK-range acknowledgement, RTT/RTO, loss by
  packet/time threshold, PTO timeout payload requeue, and Retry; it does not
  implement full RFC 9002 persistent congestion, per-space discard after
  handshake confirmation, anti-amplification limits, or fine-grained frame
  repacketization. Congestion control is advisory inside connection flush
  (direct `QuicCongestionControl.can_send`/`on_*` APIs enforce state); flow
  control covers connection and stream byte limits without stream-count
  limits or blocked-frame scheduling.
- Stream state does not expose all RESET_STREAM/STOP_SENDING semantics or
  priorities; out-of-order receive reassembly assumes overlapping bytes are
  duplicates (conflicting overlap is trimmed rather than rejected).
- Key phase rotation requires explicit `rotate_send`; there is no automatic
  AEAD confidentiality/cooldown policy.
- `QuicDriver`'s legacy `connect`/`LoopbackPair`/`pump` path stays in-memory;
  protected mode is available via `connect_protected`/`from_protected` and
  UDP helpers. HTTP/3 still uses its own codecs/in-memory driver and is not
  wired to the protected QUIC state machine.
- No interop tests against external QUIC stacks (quinn/aioquic/quiche).

### HTTP/client
- TLS integration covers HTTP/1.1 and HTTP/2 client transports and live
  loopback; `ConnectionPool.clear_partition` closes raw descriptors without
  sending close_notify. HTTP/3 remains on the in-memory QUIC driver.
- Existing HTTP/fetch/WPT behavior is unchanged; no new WPT rows were added.

## Verification
- `blood check crates/ae-net`: clean
- `blood test crates/ae-net`: 227 listed, 227 passed, 0 failed/skipped/refused
- `blood check` workspace: clean
