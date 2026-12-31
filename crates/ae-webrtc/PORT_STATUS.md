# ae-webrtc Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-webrtc`
(namespace `ae.webrtc`). It matches the Rust reference at commit `80d9660b`
and now carries the additional protocol work recorded below without modifying
the Rust reference tree.

## Implemented

- Rust reference surface: in-process SDP offer/answer (`Agent`,
  `SessionDescription`, `Role`, `DescriptionKind`), placeholder host candidate
  with `sdp_attribute`, ICE state transitions (including `Closed`),
  `loopback_deliver`.
- WebRTC 1.0 state machines from the 80d9660b delta: `SignalingState`
  (`Stable`/`HaveLocalOffer`/…/`Closed`), `IceGatheringState`
  (`New`/`Gathering`/`Complete`), `ConnectionState` derived from ICE, and
  `Agent.signaling_state`, `ice_gathering_state`, `connection_state`,
  `is_closed`, `rollback` (JSEP rollback), `finish_ice_gathering`, and
  `close`.
- Queued remote ICE candidates (candidates before descriptions apply once both
  descriptions exist), ICE token validation on candidate foundation, closed
  agent checks for offer/answer/candidate/send/delivery.
- Renegotiation support with incrementing SDP origin session version and
  transport preservation; strict SDP parsing (origin `o=` six fields and
  version, session `s=`, timing `t=`, `a=group:BUNDLE 0`, connection `c=`,
  single `m=application` section with valid port and `UDP/DTLS/SCTP
  webrtc-datachannel`, `a=mid:0`, `a=sctp-port:`, `a=setup:` role check,
  duplicate ufrag/pwd rejection, CRLF framing, optional `a=`/`i=`/`u=`/etc.
  lines, malformed-line rejection).
- SDP FINGERPRINT generation (`a=fingerprint:sha-256 <colon-hex>` from the
  deterministic agent id placeholder), parsing and validation (duplicate
  rejection, hex/colon/length checks for sha-1/256/384/512, required
  fingerprint), plus multiplexed-attribute validation for `a=rtcp-mux`,
  `a=rtcp:<port> IN IP4|IP6 <addr>`, `a=bundle-only`, and `a=ice-options`.
- STUN RFC 5389 codec (`stun.blood`): existing binding/XOR-MAPPED codec plus
  PRIORITY, USE-CANDIDATE, ICE-CONTROLLED, ICE-CONTROLLING, FINGERPRINT,
  TURN attributes (CHANNEL-NUMBER, LIFETIME, XOR-PEER-ADDRESS, DATA,
  XOR-RELAYED-ADDRESS, EVEN-PORT, REQUESTED-TRANSPORT, RESERVATION-TOKEN),
  CRC-32c/IEEE fingerprint computation and verification, `stun_encode_signed`
  (MESSAGE-INTEGRITY + FINGERPRINT), `stun_encode_fingerprinted`, and
  `stun_verify_signed`.
- ICE (`ice.blood`): role/tie-breaker resolution, USERNAME ordering,
  PRIORITY/USE-CANDIDATE checks, signed request/response/487 Role Conflict
  builders and validators. `Agent` now exposes `local_fingerprint`,
  `remote_fingerprint`, `ice_role`, `tie_breaker`,
  `create_ice_check`/`handle_ice_packet` (actually exchanges signed STUN
  checks and handles 487 role conflict retry), `ice_checks_completed`,
  `ice_nominated`, and `ice_peer_reflexive`.
- TURN (`turn.blood`): RFC 5766 long-term credential key (MD5, RFC 1321) and
  401 Unauthorized / 438 Stale Nonce bounded retry client, Allocate / Refresh
  / CreatePermission / ChannelBind / Send indication / Data indication
  handling, in-memory allocation/permission/channel state with expiry,
  ChannelData 4-byte padding framing, and server authentication/integrity
  checks.
- Bounded DTLS 1.2 record layer, handshake fragmentation/reassembly
  (out-of-order with conflict detection), HelloVerifyRequest cookie exchange,
  and client/server Finished HMAC-SHA-256 transcript state model
  (`dtls.blood`).
- Bounded SCTP common header/CRC-32c, INIT/INIT ACK/COOKIE ECHO/COOKIE ACK
  four-way handshake, DATA fragmentation/reassembly with PPID/stream state
  (`sctp.blood`).
- Bounded SRTP `SrtpSession` with AES-128-CM key derivation/keystream
  (clean-room FIPS-197 AES in `aes.blood`), HMAC-SHA1-80 authentication, and
  replay window (`srtp.blood`).
- Deterministic loopback UDP integration tests (`loopback_tests.blood`) run
  ICE check request/response and TURN allocate/refresh over real bound
  loopback `std.sys.Net` sockets with bounded receive deadlines.

## Test comparison

- Rust reference at `80d9660b`: 7 tests.
- Blood: 35 test declarations — all 7 Rust-equivalent behaviors plus the
  existing candidate parse/reject and STUN codec tests, new STUN/ICE/TURN/SDP
  tests, loopback UDP tests, and DTLS/SCTP/SRTP/AES tests.
- `blood test crates/ae-webrtc` — 35 passed, 0 failed.
- `blood lint crates/ae-webrtc` — 0 findings.

## Deliberate Blood adaptations / remaining gaps

- **Provisional answers:** `SignalingState.HaveLocalPranswer` and
  `HaveRemotePranswer` exist as variants, but no pranswer creation API is
  exposed (matching the Rust reference, which also only transitions
  Stable↔HaveLocalOffer/Closed).
- **Transport binding:** `Agent` does not open sockets itself; socket exchange
  is exercised through caller-driven loopback UDP tests. DTLS/SRTP/SCTP state
  models are not yet wired into `Agent` data delivery, and DTLS is a bounded
  record/fragment/cookie/Finished model (no X.509, ECDHE, cipher-suite
  negotiation, or DTLS 1.3). SRTP SRTCP and full SCTP congestion/SACK
  reliability are not modeled.
- **TURN:** the server is an in-memory allocation/channel/permission state
  model with loopback UDP framing; it does not bind real relay sockets or
  forward datagrams to external peers, and TURN-over-TCP/TLS and SRTCP are not
  implemented. Client 401/438 handling is bounded to four retries.
- **ICE:** connectivity checks are explicit Agent API calls rather than
  automatic candidate-pair scheduling; consent freshness, keepalives, trickle
  candidate timers, and full ICE-pair priority ordering are not implemented.
- **External stacks:** STUN/TURN/DTLS/SCTP/SRTP have not been
  integration-tested against external implementations (for example coturn or
  OpenSSL/boringtun); only deterministic in-crate and loopback tests run here.
- **SDP:** the parser intentionally accepts one `m=application` section with
  `BUNDLE 0`; multiplexed attributes are validated but generated SDP does not
  emit `a=rtcp-mux`/`a=rtcp:`/`a=bundle-only`.
