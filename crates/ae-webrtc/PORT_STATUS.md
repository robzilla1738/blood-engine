# ae-webrtc Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-webrtc`
(namespace `ae.webrtc`).

- Rust reference surface: in-process SDP offer/answer (`Agent`,
  `SessionDescription`, `Role`, `DescriptionKind`), placeholder host candidate,
  ICE state transitions, and single-payload `loopback_deliver` match the Rust
  crate (2 ported tests).
- Blood extension beyond the Rust reference:
  - `stun.blood`: RFC 5389 message encode/decode for binding request/response
    headers; MAPPED-ADDRESS, XOR-MAPPED-ADDRESS (IPv4/IPv6), USERNAME, SOFTWARE,
    REALM, NONCE, ERROR-CODE, UNKNOWN-ATTRIBUTES, MESSAGE-INTEGRITY, and raw
    attribute preservation; `stun_encode_with_integrity` and
    `stun_verify_integrity` use `std.crypto` HMAC-SHA1 over the
    length-adjusted message prefix.
  - `IceCandidate.parse`/`to_sdp` parse and format RFC 8445 candidate lines
    (optional `a=` prefix, fixed fields, paired extensions), and
    `IceCandidate.host_priority` computes the RFC 8445 host priority formula.
    `Agent` candidates expose component, transport, address, port, and type.
  (8 added tests; 10 tests total.)
- Remaining limits: no sockets, DTLS, SRTP, SCTP, TURN, ICE connectivity-check
  exchange, FINGERPRINT/ICE-CONTROLLED/ICE-CONTROLLING attributes, or
  long-term credential/nonce retry; `Agent` does not send the STUN codec's
  messages. STUN/TURN are not integration-tested against external stacks.
