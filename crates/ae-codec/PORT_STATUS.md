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
  Note: Blood's 16-bit sample scaling keeps the high byte (its original
  extended behavior); upstream `80d9660b` rounds `v * 255 / 65535`, which
  differs by one for a few low-byte values.
- **JPEG:** baseline, progressive, and lossless Huffman 8/12-bit frames, Exif
  orientation 1-8 and metadata extraction, APP2 `ICC_PROFILE` reassembly, and
  public `extract_exif_orientation` / `extract_exif_metadata` /
  `exif_orientation_inverse`. CMYK four-component DCT and lossless frames are
  converted to RGB with the same `((255 - c) * (255 - k) + 127) / 255`
  integer conversion as the Rust decoder (YCCK uses the Adobe transform-2
  path). Arithmetic-coded and hierarchical frames remain typed `Unsupported`.
- **GIF:** first-frame decoding through `decode_image` remains unchanged,
  including palette-less transparent `GIF89a` placeholders and frames with a
  local color table but no global table. Added a public animated decoding API:
  `gif_decode_animation` returning `GifAnimation` with
  `next_frame`/`frame_at`/`reset`, per-frame `GifFrame` metadata
  (`left`/`top`/`width`/`height`, `delay_ms`, `delay_cs`,
  `disposal_method`, `transparent_index`), logical-screen metadata (`width`,
  `height`, `canvas_width`, `canvas_height`, `frame_count`, `loop_count`,
  `is_animated`), transparent-canvas compositing with inter-frame
  transparency, local/global color tables, disposal methods 0/1 (keep), 2
  (restore to transparent background), and 3 (restore previous), and still
  GIFs exposed as one-frame animations. Reserved disposal values 4-7 are
  treated as keep; Plain Text extensions are skipped; the logical-screen
  background color index is not painted. Graphic Control Extension state
  resets after each image descriptor so frames without a GCE have no
  transparent index (matching the embedded WPT `/gif/reset-no-gce.gif`
  fixture).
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
- **BMP and ICO/CUR:** `decode_image` and `image_sniff` recognize `BM` BMP and
  ICO/CUR (`00 00 01 00` / `00 00 02 00`, nonzero count). The BMP DIB decoder
  supports `BITMAPCOREHEADER`/`BITMAPINFOHEADER` and V3+ headers, `BI_RGB` and
  32-bit `BI_BITFIELDS` masks, top-down and bottom-up rows, 1/4/8-bit palette
  (3- or 4-byte entries), 24-bit BGR, and 32-bit BGRA/BITFIELDS; 16-bit and
  other compressions are typed `Unsupported`. ICO/CUR selects the largest
  directory entry (area, then bit depth, then size), decodes PNG payloads
  through `decode_png`, DIB payloads through the BMP decoder with 32-bit alpha
  preference, and applies the 1-bit AND transparency mask when the 32-bit
  alpha channel is absent.
- **Animation:** unified public `AnimatedImage` / `AnimationFrame` /
  `LoopCount` (`Infinite` / `Finite(u32)`), `MAX_ANIMATION_BYTES` (128 MiB),
  `MAX_ANIMATION_FRAMES` (4096), `AnimatedImage.still`,
  `AnimatedImage.total_duration_ms`, and `decode_animation` dispatching GIF,
  WebP, APNG, AVIF/JXL (fail-closed), and still images (JPEG/BMP/ICO wrapped as
  one-frame `Finite(1)` animations). GIF loop counts map absent -> `Finite(1)`,
  explicit 0 -> `Infinite`, explicit n -> `Finite(n + 1)`; WebP 0 ->
  `Infinite`, n -> `Finite(n)` (stills `Finite(1)`); APNG 0 -> `Infinite`,
  n -> `Finite(n)`. Frame collection enforces the total decoded-frame byte and
  frame-count budget and fails with `OversizedImage`.
- **Gain maps (HDR):** `GainMapMetadata` (defaults per ISO 21496-1: offset
  1/64, gamma 1, max 1), `DecodedGainMap`, `extract_gain_map` (Ultra HDR JPEG
  APP1 XMP `hdrgm:*` attributes and APP2 MPF secondary JPEG extraction;
  `Ok(None)` when absent), and `apply_gain_map` with clamped headroom weight,
  `BaseRenditionIsHDR` inversion, sRGB linearization, per-channel gamma/log-gain
  boost, and SDR/HDR offsets. AVIF gain maps fail closed with typed
  `Unsupported` because the AV1 codec is not ported.
- **Display-size scaling:** `fit_within` computes aspect-preserving target
  dimensions without upscaling; `downscale_image` performs premultiplied-alpha
  area averaging without dark halos; `decode_image_for_size` returns
  `(natural_size, scaled_image)`. `SUPPORTED_IMAGE_MIMES`,
  `DOCUMENT_ACCEPT`, and `is_supported_image_mime` (ignoring MIME parameters,
  ASCII case-insensitive) match the upstream lists.
- **Container helpers:** `Container` adds `Bmp`, `Ico`, `Avif`, `Jxl`;
  `image_sniff` recognizes all eight signatures/brands; `applied_orientation`
  returns the Exif orientation applied by `decode_image` (1 when none; PNG is
  included because Blood's PNG decoder applies its `eXIf` orientation);
  `stored_arrangement` reverses orientation 6/8 and is tested to round-trip
  every orientation 1-8.
- **ICC:** matrix RGB display profile parsing/mapping with D50 PCS adaptation
  to D65 (the media white point `wtpt` no longer replaces the fixed D50 PCS
  illuminant, matching upstream `13dcf9ac2`). WebP `ICCP` extraction is
  supported; BMP/ICO/GIF/AVIF/JXL return `Ok(None)`.
- **Brotli:** `decompress_brotli(input, max_out)` is a full clean-room RFC 7932
  decoder: standard window headers and the large-window extension, metadata
  meta-blocks (skipped), uncompressed meta-blocks, and compressed meta-blocks
  with block types/counts/lengths, all four literal context modes and context
  maps (including inverse move-to-front), complex and simple Huffman trees,
  distance ring buffer/short/direct/prefix codes, insert-and-copy commands, and
  static dictionary words with all 121 RFC 7932 transforms over the embedded
  122,784-byte dictionary. Output is capped incrementally at `max_out`
  (`OversizedOutput`); empty input returns `Truncated`; malformed or truncated
  bitstreams return typed `Truncated`/`Invalid` errors.
- **AVIF / JPEG XL:** recognized by signature/brand (`is_avif`/`is_jxl`),
  validated for ISO BMFF top-level box bounds (`Truncated` / `Malformed` for a
  broken box chain), and rejected with typed `Unsupported` on decode,
  animation, and AVIF gain-map extraction. No pixels are fabricated; the AV1
  and JPEG XL codecs are not ported.
- **Exif metadata:** `extract_exif_metadata` and `exif_parse_tiff` decode
  little- and big-endian TIFF IFD0 plus the Exif, GPS, and Interop private
  IFDs, with ASCII, BYTE, UNDEFINED, SHORT, LONG, RATIONAL, signed integer,
  FLOAT, and DOUBLE values, loop/depth/entry limits, and typed errors for
  malformed or truncated metadata. Pointer tags are followed rather than
  exposed as values; unknown TIFF value types are skipped safely.
- **Inflate:** bounded zlib/gzip/raw HTTP deflate (ported).

## Tests

- 109 tests: the prior 108 tests are preserved and pass (the Brotli
  compressed-meta-block fail-closed test now asserts successful decompression),
  plus new Brotli coverage and upstream `80d9660b` ported coverage: BMP
  bottom-up/top-down 24-bit, 8-bit palette, 32-bit BITFIELDS,
  malformed/unsupported headers; ICO
  PNG payload preference, 32-bit alpha and 24-bit AND mask, CUR kind, bad
  directory; CMYK JPEG fixture and conversion samples, stored-arrangement
  round-trip for orientation 1-8; WebP oriented/ICC fixtures and BMP/ICO
  fixtures; gain-map XMP parsing/application, invalid headroom/capacity
  handling, standard JPEG `None`, synthetic Ultra HDR MPF APP2 extraction and
  malformed gain-map stream, quote/missing-attribute parsing; scaling
  aspect/no-upscale, premultiplied no-halo, transparent clearing,
  `decode_image_for_size`; MIME/Accept helpers; container sniff/fail-closed
  AVIF/JXL; unified `decode_animation` for GIF (including embedded WPT
  reset-no-GCE), WebP still/animated, APNG, stills, unknown formats, blend and
  canvas helpers, animation budget; palette-less GIF and local-palette/no-global
  GIF; Brotli empty/uncompressed/bounds/truncated, compressed meta-blocks,
  window sizes 10-24, large-window headers, metadata meta-blocks, static
  dictionary words and all 121 dictionary transforms, random malformed inputs;
  T234 adds a `CodecError.OversizedOutput` display check covering both zlib
  and Brotli wording; ICC D50 PCS sRGB green mapping.
- Fixtures are embedded hex or built in tests; no external files are read. The
  WPT `reset-no-gce.gif` bytes are embedded inline.

## Remaining gaps

- AVIF (AV1) and JPEG XL pixel decoding, AVIS/JXL animation decoding, AVIF
  gain-map extraction, and Exif/ICC extraction from those containers are not
  implemented; containers are sniffed, box-validated, and fail closed with
  typed `Unsupported`/`Ok(None)`.
- PNG 16-bit sample scaling keeps the high byte rather than upstream's
  rounded `v * 255 / 65535` scaling (existing Blood behavior preserved).
