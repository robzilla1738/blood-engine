# Wikipedia and lite.cnn.com release timing at 2x Retina (2027-01-01)

This directory records the new release-build 2x Retina baseline for
`en.wikipedia.org/wiki/Main_Page` and `lite.cnn.com`, both signed out and
loaded with an ephemeral profile through the packaged macOS app binary.

- `ae-shell` sha256: `b3460dd1240c2778751d1c63147cc6c4e9cb2b27ede81241a5025e3bf92efd08`
- `ae-renderer` sha256: `c78680bb73f6999dcf08e156e8c56a3adb768a2a0b84b535d9f4a79170356485`
- Window: 1024x768 content points, `backing_scale=2.0` (2x Retina), chrome 52 px.
- Command shape (from `blood-engine/`):

```
/usr/bin/time -l "/tmp/window/Blood Engine.app/Contents/MacOS/ae-shell" \
  window <url> --width 1024 --height 768 --timeout-ms 120000 \
  --script <wait_loading 15000; screenshot <png>; close>
```

Each run exited 0 with `frames_presented=1`, `script_errors=0`, and
`backing_scale=2.0`.

| site | first paint | finished page | wall | peak RSS | peak memory footprint |
| --- | ---: | ---: | ---: | ---: | ---: |
| en.wikipedia.org | 11,044.6 ms | 23,218.1 ms | 23.67 s | 2,827.3 MiB | 2,483.6 MiB |
| lite.cnn.com | 2,827.3 ms | 2,852.8 ms | 2.97 s | 696.7 MiB | 397.3 MiB |

## Comparison with the earlier 1x/old-chrome first paints

The earlier item-5 baseline measured 9,796.9 ms for Wikipedia and 2,345.0 ms
for lite.cnn.com (`../item5-visible-bugs-2027-01-01/`). The new 2x Retina
numbers above are 11,044.6 ms (+1,247.7 ms, +12.7%) and 2,827.3 ms
(+482.3 ms, +20.6%) respectively; those 2x numbers are the new baseline.
The earlier finished-page values were 21,220.6 ms and 2,377.6 ms; new peak
memory is 2,827.3 MiB RSS / 2,483.6 MiB footprint for Wikipedia and
696.7 MiB RSS / 397.3 MiB footprint for lite.cnn.com.

Files: `wikipedia.receipt.txt`, `wikipedia.time.txt`, `wikipedia.png`,
`litecnn.receipt.txt`, `litecnn.time.txt`, `litecnn.png`.
