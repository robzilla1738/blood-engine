# ae-dom Blood port — delta status (upstream 80d9660b)

Blood 0.0.26 edition of `crates/ae-dom` (namespace `ae.dom`), synced to the
Rust parity target `80d9660b` for the `47e5ce48..80d9660b` delta. All 163
existing Blood tests are preserved; **198 Blood tests pass** against **196 Rust
reference tests** at `80d9660b` (163 old + 33 new). **All 33 new Rust tests are
ported**, plus 2 extra Blood API/index tests.

## Ported in this delta

| Upstream source | Blood source | Ported behavior / tests |
|---|---|---|
| `src/storage.rs` `Atom`, `SlotBucket`, `bloom_mask_with`, `AtomInterner`, `DomIndexes` | `storage.blood`, `document_index.blood` | Compact `Atom`, order-independent `BloomMask` (`lo`/`hi` halves because Blood has no `u128`), interner size/capacity overflow, single-to-many slot buckets, live light-tree indexes for `id`, class, and lowercased tag, plus `is_in_document_tree`, `id_candidates`, `class_candidates`, `tag_candidates`, `element_local_name_atom`, `element_id`, `has_class_token`, `element_attr_bloom_bits`, `attribute_by_local_name`, `is_descendant_of`, `compare_tree_order`. 2 storage tests ported + 1 Blood index test. Mutation paths (`link`, `unlink`, attribute writes/removes) keep indexes synchronized. |
| `src/attrs.rs` `AttrStore` / shared immutable attribute lists | `attrs.blood` | Reference-counted deduplicating immutable attribute list store with interned ID/class atoms and Bloom bits, bounded cache, `intern`/`release`/`list`/`cached_count`; 1 sharing test ported (adapted from `Arc::ptr_eq`/drop to handle identity + explicit release). |
| `src/delta.rs` typed `DomDelta` / `DeltaNodeKind` | `delta.blood`, `delta_tests.blood` | Full enum set and helpers (`target_node`, `is_class_change`, `is_id_change`, `invalidates_layout`, `invalidates_base_href`); `set_delta_recording`, `delta_recording`, `has_pending_deltas`, `take_deltas`; emission on node creation, child insert/remove, attribute change, character data, shadow attach, slot assignment, and hover change. Both `dom_deltas.rs` tests ported, including the 2500-step randomized replay against a fresh walk. |
| `src/slots.rs` flattened-slot behavior, manual assignment deltas, `assigned_slot_node`, flat-tree parent | `slots.blood`, `slots_tests.blood` | `SlotAssigned` deltas for target and affected other slots; `assigned_slot_node`; `flat_tree_parent` (recomputes assignments per call). 3 flattened-slot tests ported. |
| `src/document/mutations.rs` tracked-animation bounds / lifecycle APIs, geometry transitions, offscreen throttling, suppression | `animation.blood`, `animation_tests.blood` | `layout_bounds` on `ElementTransitions`, `has_any_tracked_animations`, `sync_animation_layout_bounds`, `is_bounds_offscreen`, `has_geometry_affecting_transitions`, `next_animation_event_deadline_ms`, `advance_transition_time_ms`, `TransitionMutationGuard` with explicit `restore_transition_state_updates`, `ActiveCssAnimation` active duration/running/deadline helpers, `ActiveOpacityTransition`/`ActivePropertyTransition` `is_running_at`, offscreen infinite skip in `drain_pending_animation_events`, time-aware `has_active_transitions`/`has_active_css_animations`. 5 animation tests from `tests.rs` ported. |
| `src/document/mutations.rs` SMIL timeline methods | `smil.blood`, `smil_timeline_tests.blood` | `set_smil_time_ms`, `smil_time_ms`, `smil_time_overridden`, `smil_revision`, `add_smil_begin_instant`, `add_smil_end_instant`, `set_smil_paused`, `smil_paused`, `smil_instants`. All 6 `smil_timeline.rs` tests ported. |
| `src/html_steps.rs` element scroll offsets | `html_steps.blood`, `html_steps_tests.blood` | `set_element_scroll_offset`, `element_scroll_offset`, `element_scroll_offsets`, removal cleanup. 1 test ported. |
| `src/document/tree.rs` content types, CDATA, wholeText, PI pseudo-attributes, XML serialization | `document_ext.blood`, `html_xml.blood`, `name.blood`, `document_ext_tests.blood` | `content_type`/`set_content_type`, CDATA column and `create_cdata_section` HTML rejection / `]]>` rejection, node type 4 / `#cdata-section`, clone/import cdata preservation, `normalize()` CDATA exclusion, `wholeText`, PI pseudo-attribute parser/serializer and `pi_*` APIs with `characterData` records, `serialize_xml`, public `clone_node_into`. 4 tests from `tests.rs` ported (2 PI, CDATA, wholeText). |
| `src/forms/session.rs` + `src/html.rs` `session_html` | `forms/mod.blood`, `html.blood`, `session_tests.blood` | `selected_options`, `form_options`, dirty-value/checked/select state helpers, and session-history HTML serialization carrying live control state while never persisting password/file values. 1 test ported. |
| `src/tables.rs` table/caption/section/row/cell DOM APIs | `tables.blood`, `tables_tests.blood` | All `table_*` APIs (caption/head/foot/body creation, deletion, assignment, row insertion/deletion, section rows, cell insertion/deletion/index, row/section indices). All 4 tests ported. |
| `src/editing/mod.rs`, `src/editing/range.rs` range adoption APIs | `editing/mod.blood`, `editing/range.blood`, `editing_api_tests.blood` | Public `PointOrder`, `set_selection_range`, `validate_boundary_point`, `compare_boundary_points`, `range_set_start_collapsing`, `range_set_end_collapsing`, `range_create_contextual_fragment`; `html.blood` `create_contextual_fragment`. 1 Blood API test added. |
| `src/name.rs` XML character checks + pseudo-attributes | `name.blood` | `valid_xml_char_value`, `parse_pseudo_attributes`, `serialize_pseudo_attributes`. |
| `src/canvas.rs` path fill/stroke, blends, line caps/joins, canvas blits, per-slot revisions | `canvas.blood` | `CanvasBlendMode`, `CanvasLineCap`, `CanvasLineJoin`, `CanvasPathCommand`, `CanvasPathPaint`, `CanvasStrokeStyle`, `CanvasDrawImage`; `Document.canvas_revision`, `canvas_slot_revision`, revision bumps on fill/stroke/blit/put/clear (`clear` only when a bitmap existed); `fill_canvas_path` (none-zero/even-odd scanline fill, quadratic/cubic flattening, alpha compositing), `stroke_canvas_path` (distance mask, butt/round/square caps, miter/round/bevel joins), `draw_canvas_from_canvas` with self-blit snapshot, cross-slot blit, untouched-source `copy` clearing, and axis-aligned fast path matching exact general compositing across blends. All 4 upstream canvas tests ported. |
| Template / shadow namespace updates | existing `document.blood`, `html.blood`, `on_inserted` paths | Baseline already carried template contents, arbitrary namespace elements/attributes, and shadow namespace/options handling; all existing template/shadow tests remain green and the new `DomDelta` replay covers shadow attach + slot assignment. |

## Remaining gaps (exact)

- **Shared attribute store wiring.** `attrs.blood` implements the bounded
  deduplicating immutable attribute list store (with a ported sharing test),
  but `Document` still keeps its existing append-only flat `attrs: Vec<Attr>`
  span storage (`columns.attr_start` / `columns.attr_count`) plus the live
  indexes. `set_attribute`, `remove_attribute`, `write_attribute_ns_raw`,
  `attribute_at`, `attribute_ns_at`, `attribute_pairs*`, and cloning all read or
  mutate the flat span storage directly, including in-place value rewrites and
  span compaction on removal. Routing these through `AttrStore` handles would
  require a per-node attr-list handle column, handle lifetime/release on node
  clone/remove/document close, and preserving the existing in-place mutation and
  removal positions; that integration was evaluated as too invasive for this
  delta without risking the 194 pre-existing tests, so it remains the exact
  remaining structural gap. Behavior and the standalone store test are
  unchanged.
- **DOM-06 `NodeIterator`/`TreeWalker`.** Not present in the Rust `80d9660b`
  target either (`crates/ae-dom/src/lib.rs` still lists node iterators as not
  implemented); no oracle APIs/tests exist to port. The upstream range-adoption
  surface (`set_selection_range`, boundary validation/comparison, collapsing
  setters, contextual fragments) is ported. Mixed light/shadow selection
  policy remains caller-side as in Rust (`Range.from_points` /
  `set_selection_range` accept already-validated per-tree points).
- **Transition suppression guard.** Blood has no `Drop`; upstream RAII
  `TransitionMutationGuard` is a value returned by
  `suppress_transition_state_updates()` and must be released with
  `restore_transition_state_updates(guard)`. The ported test calls it
  explicitly.
- **Clock-free animation activity checks.** To avoid new `std.sys.Clock`
  service requirements rippling into non-DOM crates, `has_active_transitions`,
  `has_active_css_animations`, and `has_geometry_affecting_transitions` read
  the host-set `transition_clock_ms` and fall back to `0.0` when no host clock
  is set, instead of reading wall time. Hosts that set the transition clock get
  exact upstream behavior.
- **`flat_tree_parent` cache.** Blood has no per-call `OnceCell`; the ported
  `Document.flat_tree_parent(node)` recomputes `SlotAssignments::collect` for
  the document instead of caching it per walk. Results match upstream.
- **`SlotBucket::Many` collision storage.** Uses a `Vec<NodeSlot>` instead of a
  `HashSet`, so collision removal is linear while results and single-element
  promotion/demotion match.
- **`AnimationBounds` alias.** Blood rejects tuple type aliases; the bounds
  tuple `(f64, f64, f64, f64)` is used directly in signatures/tests.
- **Preexisting lint advice.** `blood lint crates/ae-dom` reports 0 errors / 0
  warnings; one preexisting advice remains for `Document.find_text`'s two
  boolean parameters (untouched public API from the earlier port).

## Verification

- `blood test crates/ae-dom` — **198 passed / 0 failed** (196 upstream-equivalent + 2 extra Blood API/index tests).
- `blood check` (workspace) — ok.
- `blood lint crates/ae-dom` — 0 errors / 0 warnings; only the preexisting `find_text` bool-param advice remains.
- `blood check` (full workspace) — **ok**. No files outside
  `blood-engine/crates/ae-dom/**` were changed; no `ae-js-vm`/`ae-runtime`
  test adaptation was required.

## T254 transition clock underflow hardening

- `Document.transition_time_ms` saturates to `0.0` when the sampled clock is
  earlier than the document's recorded transition epoch instead of trapping on
  unsigned subtraction. This was a pre-existing failure in
  `interactive input click dispatches trusted events and follows a link`
  (reproduced on main at `0bf13c916` when layout and interactive hosts sample
  different clocks) and unblocks the T254 cross-crate verification run.
- T254 verification: `blood test "ae.shell.interactive input click dispatches trusted events and follows a link" --timeout 180` passes after the saturating transition-clock guard.
