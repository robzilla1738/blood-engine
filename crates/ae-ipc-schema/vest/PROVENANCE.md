# Vest fixture provenance

Copied verbatim from Rust Aux Engine commit `80d9660b`
(`crates/ae-ipc-schema/vest/*.vest`). The Blood tests verify these generated
specifications byte-for-byte against `ae.idl.generate_vest_specs` compiled
from `testdata/idl/*.aeidl`, and verify every `MAX_*` bound against the Blood
codec modules in `generated/`.
