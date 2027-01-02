# Third-party notices

The MIT license for Aux Engine / Blood Engine covers the project's own code.
The following materials retain their upstream terms. Keep their notices with
distributions that include them. The standalone Blood Engine workspace has no
Cargo or pnpm dependencies; it uses only the Blood standard library and direct
FFI calls to operating system libraries (AppKit, Metal, CoreText,
CoreFoundation, Security, libc, and `libvulkan`). If you build the separate
upstream Rust reference workspace, Cargo and pnpm dependencies carry their own
licenses.

## Test fixtures

- [html5lib tests](https://github.com/robzilla1738/aux-engine/tree/main/crates/ae-html/tests/html5lib/)
  (including encoding test vectors under `crates/ae-encoding/testdata/encoding/`)
  include their
  [license](https://github.com/robzilla1738/aux-engine/blob/main/crates/ae-html/tests/html5lib/LICENSE) (MIT).
- [Web Platform Tests](https://github.com/web-platform-tests/wpt) include
  [tree construction fixtures](https://github.com/robzilla1738/aux-engine/tree/main/crates/ae-html/tests/html5lib/tree-construction/wpt/),
  CSS cascade/selector/color fixtures (`crates/ae-style/testdata/wpt/`,
  `crates/ae-shell-headless/testdata/wpt/`), encoding tables/tests
  (`crates/ae-encoding/testdata/wpt_encoding/`), URL/URLSearchParams vectors
  (`crates/ae-url/`), and accessibility fixtures (`crates/ae-a11y/accname_wpt_data.blood`).
  See the
  [three-clause BSD notice](https://github.com/robzilla1738/aux-engine/blob/main/crates/ae-html/tests/html5lib/tree-construction/wpt/WPT-LICENSE.md).
- `crates/ae-shell-headless/testdata/fonts/Ahem.ttf` is the W3C CSS Ahem test
  font used by WPT reftests (distributed alongside WPT fixtures under public
  domain / CC0 terms).
- The [Test262 executor tests](https://github.com/robzilla1738/aux-engine/blob/main/crates/ae-testing/src/test262_vm.rs) include
  a Sputnik evaluation-order fixture. Copyright 2009 the Sputnik authors.
  All rights reserved. The Test262 license appears below.

## Standards data and derived tables

- [Unicode](https://www.unicode.org/license.txt) data includes CLDR 49.0.0
  locale tables (`crates/ae-js-vm/intl/cldr49/data.blood`), UTS #35 / BCP 47
  alias tables, bidi data, Unicode character properties, and emoji sequences
  (Unicode License v3, reproduced below).
- **WHATWG Encoding indexes (`crates/ae-encoding/encoding_data.blood`):**
  single-byte, label, and multi-byte decode/encode tables derived from
  [`encoding_rs`](https://github.com/hsivonen/encoding_rs) 0.8.44 (WHATWG
  `indexes.json`), Mozilla Foundation & contributors, dual-licensed under
  **Apache-2.0 OR MIT**.
- **Mozilla Public Suffix List (`crates/ae-url/psl_data.blood`):** 10,637 ICANN
  and private suffix rules from the
  [Public Suffix List](https://publicsuffix.org/), licensed under the
  **Mozilla Public License Version 2.0 (MPL-2.0)**
  (<https://www.mozilla.org/en-US/MPL/2.0/>).
- **Brotli static dictionary and transforms (`crates/ae-codec/brotli_data.blood`):**
  122,784-byte static dictionary, 4 × 512 context lookup table, 208-byte
  prefix/suffix pool, and 121 word transforms from IETF RFC 7932 Appendix A /
  [Google Brotli](https://github.com/google/brotli), licensed under the
  **MIT License** (`Copyright (c) 2009, 2010, 2013-2016 by the Brotli Authors`).
- The [CSS property snapshot](https://github.com/robzilla1738/aux-engine/blob/main/crates/ae-specgen/specs/css-properties.json)
  uses W3C WebRef. The [snapshot manifest](https://github.com/robzilla1738/aux-engine/blob/main/crates/ae-specgen/specs/SOURCES.json)
  identifies the standards and revisions used by the generator.
- **Host timezone data (not vendored):** `crates/ae-js-vm/date.blood` reads
  TZif zoneinfo files from the host operating system at runtime (derived from
  the public-domain [IANA Time Zone Database](https://www.iana.org/time-zones)).
- **Clean-room implementations from public specifications:** Blood Engine
  implements AVIF/AV1 (`ISO/IEC 23008-12` / AV1 specification), JPEG XL
  (`ISO/IEC 18181-1` Annexes D–K), JPEG 2000 / JPXDecode (`ISO/IEC 15444-1`),
  JBIG2Decode (`ISO/IEC 14492`), PDF Standard Security Handler R2–R6
  (`ISO 32000-1 §7.6` and `ISO 32000-2 §7.6.4`), and small curated UAX #14
  South-East Asian word lists (`crates/ae-text/linebreak_dict.blood`) directly
  from public specifications without bundling or linking external codecs or
  crypto libraries. External tools such as `ffmpeg`/`libsvtav1`, `djxl`, and
  `openssl` are development-only reference/fixture generators and are not
  shipped or linked.

See [corpus pins](https://github.com/robzilla1738/aux-engine/blob/main/corpus-pins.toml) for the external test suites and
reference tools downloaded separately during development.

## Unicode license

```text
UNICODE LICENSE V3

COPYRIGHT AND PERMISSION NOTICE

Copyright © 1991-2026 Unicode, Inc.

NOTICE TO USER: Carefully read the following legal agreement. BY
DOWNLOADING, INSTALLING, COPYING OR OTHERWISE USING DATA FILES, AND/OR
SOFTWARE, YOU UNEQUIVOCALLY ACCEPT, AND AGREE TO BE BOUND BY, ALL OF THE
TERMS AND CONDITIONS OF THIS AGREEMENT. IF YOU DO NOT AGREE, DO NOT
DOWNLOAD, INSTALL, COPY, DISTRIBUTE OR USE THE DATA FILES OR SOFTWARE.

Permission is hereby granted, free of charge, to any person obtaining a
copy of data files and any associated documentation (the "Data Files") or
software and any associated documentation (the "Software") to deal in the
Data Files or Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, and/or sell
copies of the Data Files or Software, and to permit persons to whom the
Data Files or Software are furnished to do so, provided that either (a)
this copyright and permission notice appear with all copies of the Data
Files or Software, or (b) this copyright and permission notice appear in
associated Documentation.

THE DATA FILES AND SOFTWARE ARE PROVIDED "AS IS", WITHOUT WARRANTY OF ANY
KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT OF
THIRD PARTY RIGHTS.

IN NO EVENT SHALL THE COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE
BE LIABLE FOR ANY CLAIM, OR ANY SPECIAL INDIRECT OR CONSEQUENTIAL DAMAGES,
OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THE DATA
FILES OR SOFTWARE.

Except as contained in this notice, the name of a copyright holder shall
not be used in advertising or otherwise to promote the sale, use or other
dealings in these Data Files or Software without prior written
authorization of the copyright holder.
```

## W3C WebRef license

```text
MIT License

Copyright (c) 2020 World Wide Web Consortium

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Test262 license

```text
Test262: ECMAScript Test Suite ("Software") is protected by copyright and is being
made available under the  "BSD License", included below. This Software may be subject to third party rights (rights
from parties other than Ecma International), including patent rights, and no licenses under such third party rights
are granted under this license even if the third party concerned is a member of Ecma International.  SEE THE ECMA
CODE OF CONDUCT IN PATENT MATTERS AVAILABLE AT https://www.ecma-international.org/ipr FOR
INFORMATION REGARDING THE LICENSING OF PATENT CLAIMS THAT ARE REQUIRED TO IMPLEMENT ECMA INTERNATIONAL STANDARDS*.

Copyright (C) 2012 Ecma International
All rights reserved.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
following conditions are met:
1.   Redistributions of source code must retain the above copyright notice, this list of conditions and the following
     disclaimer.
2.   Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the
     following disclaimer in the documentation and/or other materials provided with the distribution.
3.   Neither the name of the authors nor Ecma International may be used to endorse or promote products derived from
     this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE ECMA INTERNATIONAL "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
SHALL ECMA INTERNATIONAL BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH
DAMAGE.

* Ecma International Standards hereafter means Ecma International Standards as well as Ecma Technical Reports
```

## Blood `pkg/objc` block runtime subset (`crates/objc/block.blood`)

```text
MIT License

Copyright (c) 2026 Anomaly

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
