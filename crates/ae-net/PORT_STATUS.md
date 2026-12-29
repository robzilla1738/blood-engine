# ae-net Blood port status (T30b)

This edition keeps the 173 pre-existing tests passing and now runs **196 tests**
(196 passed in `blood test crates/ae-net`). It materially closes the TLS,
X.509, and QUIC protection gaps versus the Rust crate while remaining an
unaudited, non-production implementation.

> **Security warning:** Blood's `std.crypto`, `ae.storage.crypto`, and this TLS
> and QUIC stack are early, **unaudited**, and not ready for production. Do not
> treat this implementation as providing production-grade transport security.
> No platform trust store loader exists; default `client_config` performs only
> structural certificate checks, not trust-anchor authentication.

## Implemented in this pass

### TLS 1.3 key schedule and record protection (`tls_crypto.blood`)
- RFC 8446 `HKDF-Expand-Label`, `Derive-Secret`, early secret, handshake
  secret, master secret, traffic secrets, traffic key/IV, Finished key and
  verify_data, and `traffic upd` key update using `std.crypto` HKDF-SHA256,
  HMAC-SHA256, SHA-256, and AES-128-GCM.
- `TLS_AES_128_GCM_SHA256` record sealing/opening with 5-byte TLS 1.3 header,
  inner content type, zero-padding stripping, per-direction sequence numbers,
  nonce XOR, AEAD tag verification, tamper/wrong-sequence/replay rejection,
  record-size limits, and sequence-exhaustion refusal.
- Encrypted alert sealing and alert code/name mapping (all RFC 8446 / IANA
  alert codes), close_notify state, and fatal-alert failed state.
- Known-answer tests: RFC 8448 early/derived/handshake secret vector, an
  independently computed HKDF/traffic-key/Finished/AES-GCM record vector, and
  tamper/sequence/replay/key-update/close_notify/alert tests.

### X.509 parsing and validation (`x509.blood`)
- Clean-room DER TLV parser (rejects indefinite/non-minimal/truncated lengths),
  X.509 Certificate/TBSCertificate/Name/Validity/SPKI, UTCTime and
  GeneralizedTime to Unix seconds, serial, issuer/subject, commonName.
- Extensions: BasicConstraints (cA + pathLenConstraint), KeyUsage
  (keyCertSign), SubjectAltName dNSName + iPAddress (IPv4/IPv6),
  SubjectKeyIdentifier, AuthorityKeyIdentifier.
- RFC 6125 ASCII hostname matching with leftmost-label wildcard rules and IP
  SAN matching; CN fallback only when no SAN entries exist.
- Chain verification against explicit roots: validity at supplied Unix time,
  issuer/subject linkage, CA BasicConstraints (pathLen enforced), KeyUsage
  keyCertSign when present, AKI/SKI agreement when present, and signature
  verification on every path edge.
- Signature algorithms: RSA PKCS#1 v1.5 SHA-256/384/512 and ECDSA P-256
  SHA-256 (via `ae.storage.crypto`), with DER ECDSA `r||s` conversion.
- Tests: fixture self-signed certificate parse/hostname/validity/tamper, plus a
  generated RSA root (pathLen 1) -> intermediate (pathLen 0) -> wildcard leaf
  chain (`*.example.test`, `example.test`, `127.0.0.1`) with missing
  intermediate/wrong root/expired/tampered/keyUsage rejection tests.

### TLS handshake and connection integration (`tls.blood`, `client.blood`, `tls_loopback_tests.blood`)
- Clean-room ECDHE X25519 handshake over the existing control-plane framing:
  ClientHello/ServerHello transcript hashing, RFC 8446 handshake/application
  key schedule, RSA-PSS SHA-256 CertificateVerify signed by the server's
  PKCS#8 RSA key (verified with the leaf X.509 SPKI), server Finished, and
  client Finished encrypted under client handshake keys.
- Application traffic keys installed on both ends; all post-handshake HTTP/1.1
  and HTTP/2 traffic in `HttpClient` is now encrypted/decrypted through
  AES-128-GCM records (`Transport` carries a `ClientTlsStream`), including
  timeout-aware nonblocking reads, queued KeyUpdate/alert writes, and
  close_notify on connection close.
- Server-side record layer wired into live loopback TLS tests; the existing
  HTTP/1.1, HTTP/2 ALPN, and HTTP/2 connection-reuse tests now exercise
  encrypted application data end to end.
- `ClientConfig` verifier modes: `client_config_with_verifier` pinning callback
  (existing API), new `client_config_with_roots` explicit X.509 root store,
  and structural-only `client_config` (parse + hostname + validity; no trust
  anchors). `WebPkiServerVerifier.verify` validates chain/hostname/time.
- Handshake entropy is supplied through `ClientConfig.with_entropy(seed)` (or
  `HttpClient.with_entropy_seed(seed)`): at least 32 caller-provided random
  bytes are expanded with HKDF-SHA256 together with a per-client connection
  nonce and clock reading into an X25519 ephemeral key and client random.
  Live loopback tests seed from `std.sys.Random`; the handshake fails closed
  when no seed is configured.
- Connection APIs for sealing/opening application records, feeding ciphertext
  incrementally, draining plaintext/pending records, KeyUpdate, close_notify,
  and peer close/alert state; encrypted bad-record/malformed-record failures
  queue mapped fatal alerts for the peer.

### QUIC packet protection and frame codecs (`quic_protection.blood`, `quic.blood`)
- Real RFC 9001 v1 protection layer:
  - Initial secret and client/server Initial keys from the DCID, verified
    against the RFC 9001 Appendix A vector.
  - QUIC key/IV/HP derivation for AES-128-GCM/SHA-256, AES-256-GCM/SHA-384,
    and ChaCha20-Poly1305/SHA-256; `quic ku` KeyUpdate.
  - AES-GCM (128/256) and ChaCha20-Poly1305 packet AEAD; clean-room
    AES-128/256 block encryption (FIPS 197 vectors) and ChaCha20 header
    protection mask (independent vector); header protection add/remove with
    reserved-bit/fixed-bit validation.
  - Packet number encoding/truncation, RFC 9000 Appendix A decoding, packet
    protect/unprotect, 1200-byte padded Initial builder, long-header parser,
    and an independently computed protected Initial packet vector.
  - Retry integrity tag generation/verification (RFC 9001 §5.8, vector), Retry
    packet builder, tamper/wrong-ODCID rejection.
  - QUIC variable-length integers (boundary/error tests) and frame
    encode/decode round-trips for PADDING, PING, ACK, CRYPTO, STREAM,
    MAX_DATA, PATH_CHALLENGE, PATH_RESPONSE, CONNECTION_CLOSE (transport and
    application), and HANDSHAKE_DONE.
- `quic.blood` keeps the existing in-memory driver/loopback stream API and its
  Rust-ported handshake/stream test; added config-validation tests matching
  Rust error paths and an end-to-end protected Initial flight + Retry + 1-RTT
  key integration test using TLS traffic secrets.

### Dependency note
- `crates/ae-net/package.blood` now depends on workspace `ae-storage` for
  RSA/ECDSA public-key verification and RSA-PSS signing. No external/unfetched
  package was added.

## Remaining gaps (honest list)

### TLS handshake/protocol
- The handshake message framing is a **clean-room control exchange**, not wire
  compatible with standard TLS 1.3 / rustls peers. Real ClientHello,
  ServerHello, EncryptedExtensions, Certificate, CertificateVerify, Finished
  TLS handshake message encodings, extension negotiation, HelloRetryRequest,
  PSK/resumption, 0-RTT/early data, session tickets, record_size_limit, and
  client certificates are not implemented.
- Single cipher suite and hash: TLS_AES_128_GCM_SHA256 / SHA-256 only.
- Server CertificateVerify accepts RSA PKCS#8 keys and signs with RSA-PSS
  SHA-256; ECDSA/Ed25519 server keys are rejected with an alert. The client
  handshake verifies RSA-PSS only (the X.509 module has ECDSA P-256 verify but
  the TLS handshake does not dispatch to it).
- No platform trust store loader (`RootCertStore` accepts DER roots supplied by
  the embedder; no PEM/system root API). Default `client_config` is structural
  only and does not authenticate the peer chain.
- Default `HttpClient.new` / `client_config` has no entropy seed and therefore
  fails closed for HTTPS. Adding `std.sys.Random` to `HttpClient.fetch` would
  propagate a new capability row to workspace callers such as
  `ae-shell-headless` (outside this task's allowed edit scope), so embedders
  must seed a client via `ClientConfig.with_entropy` or
  `HttpClient.with_entropy_seed` using OS random bytes; the server handshake
  path uses `std.sys.Random` directly for RSA-PSS salt generation.
- No PKI features beyond the list above: no CRL/OCSP/revocation, policy/name
  constraints, extendedKeyUsage, Ed25519/PSS/P-384 certificate signatures,
  IDNA/punycode, or IPv6 wildcard edge cases. Timestamps are validated for
  field ranges but not exact calendar day bounds.
- TLS key material lives in `Vec<u8>` and is not explicitly zeroized; alert
  handling is defensive but not exhaustively tested against every malformed
  handshake state. Crypto remains unaudited by Blood's own warning.

### QUIC
- `QuicDriver` is still the in-memory endpoint/stream model: `handle_datagram`
  and `take_transmits` do not drive protected UDP datagrams, and `pump` still
  transfers streams directly in-process. No OS socket/UDP transport, no full
  QUIC state machine (Initial/Handshake/1-RTT transitions, ACK/loss recovery,
  congestion control, flow control, connection IDs, stream state, connection
  close timers).
- `quic_protection.blood` provides packet protection, key derivation, KeyUpdate,
  Retry integrity, varints, and a subset of frame codecs; it is not a complete
  QUIC endpoint. Not implemented: generic long/short-header packet builder for
  Handshake/1-RTT, key phase bit toggling/packet-number-space bookkeeping,
  Retry token issue/validation and state transitions, coalesced packets,
  version negotiation, NEW_CONNECTION_ID/RESET_STREAM/STOP_SENDING/MAX_STREAM
  DATA/MAX_STREAMS/DATAGRAM frames, and TLS-over-QUIC CRYPTO stream reassembly.
- No QUIC connection-level tests against external stacks (e.g. quinn/aioquic).

### HTTP/client
- TLS integration covers HTTP/1.1 and HTTP/2 client transports and the live
  loopback harness; `ConnectionPool.clear_partition` closes raw descriptors
  without sending close_notify. HTTP/3 remains on the in-memory QUIC driver and
  does not use the new protected packet layer yet.
- Existing HTTP/fetch/WPT behavior is unchanged; no new WPT rows were added in
  this pass.

## Verification
- `blood check crates/ae-net`: clean
- `blood test crates/ae-net`: 196 listed, 196 passed, 0 failed/skipped/refused
- `blood check` workspace: clean (recorded in task report)
