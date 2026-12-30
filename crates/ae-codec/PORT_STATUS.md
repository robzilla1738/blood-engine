# ae-codec Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-codec`
(namespace `ae.codec`).

## Status

- **PNG:** non-interlaced and Adam7-interlaced decoding for grayscale
  (1/2/4/8/16-bit), RGB (8/16-bit), indexed (1/2/4/8-bit), grayscale+alpha
  (8/16-bit), and RGBA (8/16-bit) images. 16-bit samples expand to RGBA8 using
  the high byte; `tRNS` compares native precision. Filters use per-pass `bpp`.
  `eXIf` chunks expose Exif orientation through `extract_exif_orientation` and
  full metadata through `extract_exif_metadata`, and orientation is applied in
  `decode_png`/`decode_image` (1-8, with or without a leading `Exif\0\0`
  prefix). `iCCP` profiles are inflated by `extract_icc_profile` and feed
  `parse_icc_profile`. Unknown critical chunks remain typed errors; other
  ancillary chunks are CRC-checked and ignored. Animated PNG is exposed through `png_decode_animation`
  returning `PngAnimation` with `next_frame`/`frame_at`/`reset`, per-frame
  `PngFrame` metadata (`frame_x`/`frame_y`/`frame_width`/`frame_height`,
  `delay_num`/`delay_den`/`delay_ms`, `dispose_op`, `blend_op`), animation
  metadata (`width`, `height`, `canvas_width`, `canvas_height`, `frame_count`,
  `loop_count`, `orientation`, `is_animated`), `acTL`/`fcTL`/`fdAT` sequence
  validation, default-image participation, source/over blending,
  none/background/previous disposal, and still PNGs as one-frame animations;
  `decode_png`/`decode_image` continue to return the default image.
- **JPEG:** baseline, progressive, and lossless Huffman 8/12-bit frames, Exif
  orientation 1-8 and metadata extraction, APP2 `ICC_PROFILE` reassembly, and
  public `extract_exif_orientation` / `extract_exif_metadata` /
  `exif_orientation_inverse`. CMYK/YCCK, arithmetic-coded, and hierarchical
  frames remain typed `Unsupported` (matches the Rust reference).
- **GIF:** first-frame decoding through `decode_image` remains unchanged.
  Added a public animated decoding API: `gif_decode_animation` returning
  `GifAnimation` with `next_frame`/`frame_at`/`reset`, per-frame `GifFrame`
  metadata (`left`/`top`/`width`/`height`, `delay_ms`, `delay_cs`,
  `disposal_method`, `transparent_index`), logical-screen metadata (`width`,
  `height`, `canvas_width`, `canvas_height`, `frame_count`, `loop_count`,
  `is_animated`), transparent-canvas compositing with inter-frame
  transparency, local/global color tables, disposal methods 0/1 (keep), 2
  (restore to transparent background), and 3 (restore previous), and still
  GIFs exposed as one-frame animations. Reserved disposal values 4-7 are
  treated as keep; Plain Text extensions are skipped; the logical-screen
  background color index is not painted.
- **WebP:** lossy VP8, lossless VP8L, extended ALPH (raw/lossless, all
  filters), extended `ICCP` extraction through `extract_icc_profile`, Exif
  orientation 1-8 applied in `decode_image`/`webp_decode_webp` (including
  animation canvases), Exif metadata extraction through
  `extract_exif_metadata`, and a public animated decoding API:
  `webp_decode_animation` returning `WebpAnimation` with
  `next_frame`/`frame_at`/`reset`, per-frame `WebpFrame` metadata
  (`frame_x`/`frame_y`/`frame_width`/`frame_height`, `duration_ms`,
  `alpha_blend`, `dispose_background`), animation metadata (`width`, `height`,
  `canvas_width`, `canvas_height`, `frame_count`, `loop_count`,
  `background_rgba`, `orientation`, `is_animated`), source-over alpha blending,
  background disposal, and still images exposed as one-frame animations. ANIM
  background color fill remains opt-in (`set_background_fill` /
  `background_fill_enabled`) because the specification treats it as a hint and
  the default stays transparent black.
- **Exif metadata:** `extract_exif_metadata` and `exif_parse_tiff` decode
  little- and big-endian TIFF IFD0 plus the Exif, GPS, and Interop private
  IFDs, with ASCII, BYTE, UNDEFINED, SHORT, LONG, RATIONAL, signed integer,
  FLOAT, and DOUBLE values, loop/depth/entry limits, and typed errors for
  malformed or truncated metadata. Pointer tags are followed rather than
  exposed as values; unknown TIFF value types are skipped safely.
- **Inflate:** bounded zlib/gzip/raw HTTP deflate (ported).
- **ICC:** matrix RGB display profile parsing/mapping (ported; other classes
  and color spaces remain typed `Unsupported`).

## Tests

- 66 tests: all 32 Rust reference tests plus generated-fixture coverage for
  animated WebP blending/disposal/iteration and optional ANIM background fill,
  lossy animation frames, WebP ICCP and Exif orientation, Exif metadata/inverse
  helpers, PNG 16-bit samples and `tRNS`, sub-byte grayscale, Adam7 8-bit/16-bit
  decoding, PNG eXIf orientation application/extraction, PNG iCCP extraction
  with `parse_icc_profile`, PNG unknown ancillary/critical chunk handling,
  programmatically generated APNG fixtures covering default-image participation,
  offset frames, delays/loops, blend/dispose operations, still PNGs, and
  malformed/truncated APNG streams, and programmatically generated GIF animation
  fixtures covering two-frame compositing, loop metadata, inter-frame
  transparency, local/global palettes, disposal methods, still GIFs, and
  truncated/malformed streams.
- Fixtures are embedded hex or built in tests; no external files are read.
