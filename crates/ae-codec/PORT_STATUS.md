# ae-codec Blood port — status

This package is the Blood 0.0.26 edition of `crates/ae-codec`
(namespace `ae.codec`).

## Status

- **PNG:** non-interlaced and Adam7-interlaced decoding for grayscale
  (1/2/4/8/16-bit), RGB (8/16-bit), indexed (1/2/4/8-bit), grayscale+alpha
  (8/16-bit), and RGBA (8/16-bit) images. 16-bit samples expand to RGBA8 using
  the high byte; `tRNS` compares native precision. Filters use per-pass `bpp`.
  Unknown critical chunks remain typed errors; ancillary chunks other than
  `tRNS` are CRC-checked and ignored.
- **JPEG:** baseline, progressive, and lossless Huffman 8/12-bit frames, Exif
  orientation 1-8, APP2 `ICC_PROFILE` reassembly, and public
  `extract_exif_orientation` / `exif_orientation_inverse`. CMYK/YCCK,
  arithmetic-coded, and hierarchical frames remain typed `Unsupported` (matches
  the Rust reference).
- **GIF:** first frame on a transparent logical screen (matches the Rust
  reference).
- **WebP:** lossy VP8, lossless VP8L, extended ALPH (raw/lossless, all
  filters), extended `ICCP` extraction through `extract_icc_profile`, Exif
  orientation 1-8 applied in `decode_image`/`webp_decode_webp` (including
  animation canvases), and a public animated decoding API:
  `webp_decode_animation` returning `WebpAnimation` with
  `next_frame`/`frame_at`/`reset`, per-frame `WebpFrame` metadata
  (`frame_x`/`frame_y`/`frame_width`/`frame_height`, `duration_ms`,
  `alpha_blend`, `dispose_background`), animation metadata (`width`, `height`,
  `canvas_width`, `canvas_height`, `frame_count`, `loop_count`,
  `background_rgba`, `orientation`, `is_animated`), source-over alpha blending,
  background disposal, and still images exposed as one-frame animations.
- **Inflate:** bounded zlib/gzip/raw HTTP deflate (ported).
- **ICC:** matrix RGB display profile parsing/mapping (ported; other classes
  and color spaces remain typed `Unsupported`).

## Tests

- 49 tests: all 32 Rust reference tests plus generated-fixture coverage for
  animated WebP blending/disposal/iteration, lossy animation frames, WebP ICCP
  and Exif orientation, Exif metadata/inverse helpers, PNG 16-bit samples and
  `tRNS`, sub-byte grayscale, and Adam7 8-bit/16-bit decoding.
- Fixtures are embedded hex or built in tests; no external files are read.
