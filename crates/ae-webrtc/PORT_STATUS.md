# ae-webrtc Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-webrtc`
(namespace `ae.webrtc`). It matches the Rust reference at commit `80d9660b`.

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
- Existing STUN RFC 5389 codec (`stun.blood`) and `IceCandidate.parse`/
  `to_sdp`/`host_priority` extensions retained.

## Test comparison

- Rust reference at `80d9660b`: 7 tests.
- Blood: 15 test declarations — all 7 Rust-equivalent behaviors (loopback,
  truncated SDP/early send, rollback/gathering, queued candidates,
  renegotiation, malformed SDP/CRLF, close) plus the existing candidate
  parse/reject and STUN codec tests.
- `blood test crates/ae-webrtc` — passed; `blood lint crates/ae-webrtc` — 0
  findings.

## Deliberate Blood adaptations / remaining gaps

- **Provisional answers:** `SignalingState.HaveLocalPranswer` and
  `HaveRemotePranswer` exist as variants, but no pranswer creation API is
  exposed (matching the Rust reference, which also only transitions
  Stable↔HaveLocalOffer/Closed).
- **Remaining protocol gaps:** no sockets, DTLS, SRTP, SCTP, TURN, ICE
  connectivity-check exchange (the STUN codec is not sent by `Agent`), no
  FINGERPRINT or ICE-CONTROLLED/ICE-CONTROLLING attributes, no long-term
  credential/nonce retry, and no multiplexed bundle/rtcp attribute handling.
  STUN/TURN are not integration-tested against external stacks.
