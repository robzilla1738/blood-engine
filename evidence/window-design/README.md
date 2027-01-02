# Window design evidence (2027-01-01)

Screenshots of the headed release window (1000x700 content points, 2x Retina
WindowServer capture) with only public/local fixture content and no private
data:

- `light.png`: light theme, two local tabs (`Start`, `Design Notes`).
- `dark.png`: dark theme, two local tabs (`Notes`, `Design Notes`).
- `new-tab.png`: New Tab internal page opened from the address bar.
- `error-page.png`: `https://nope.invalid/` DNS error page with Try again and
  New tab buttons.
- `nine-tabs.png`: nine local tabs open, showing the active tab and overflowed
  quiet tabs.

Capture command: `screencapture -l <window-number> -x <png>` against the built
`/tmp/window/Blood Engine.app` release app.
