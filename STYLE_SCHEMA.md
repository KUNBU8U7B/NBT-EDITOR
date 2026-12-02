# Stylesheet Schema — NBT Editor (Fase B, `main.hpp`)

Aplikasi **native C++** (`gfx::Canvas` + `ui::Node`), **bukan HTML/CSS sungguhan**. Stylesheet adalah
**data**, satu file, mudah dibaca; **tidak ada kode yang dieksekusi** (tidak ada `eval`). `app/src/main.hpp`
memuatnya (`style::loadStyleJson`) dan menerapkannya ke `gfx::Theme` / `ui::Node` tanpa menulis ulang renderer.

- Bundled: `app/assets/style.json`
- Contoh lengkap: `app/assets/style.example.json`
- Empty/partial → default compiled; app identik seperti tanpa stylesheet.
- Field tak dikenal di-ignore (forward-compatible); JSON rusak → `loadStyleJson` return `false`, state aman.
- `schemaVersion` (sekarang `1`).

## Tingkat yang sudah wired (Fase B) vs siap (Fase C)

**Sudah diterapkan ke app:**
- `theme.light` / `theme.dark` → `style::applyTheme(gfx::Theme, sheet, dark)`. Warna `#RRGGBB` / `#RRGGBBAA` /
  `[r,g,b(,a)]`. Nama field = `gfx::Theme` (`primary`, `onPrimary`, `secondary`, `background`, `surface`,
  `onSurface`, `onSurfaceMuted`, `outline`, `error`, `errorContainer`, `success`, `scrim`).
- `style::applyComponent(ui::Node, ComponentStyle)`: `bg`,`fg`,`border`,`borderW`,`radius`,`bold`,`opacity`.

**Sudah diparsing & tersimpan (perlu wiring bertahap di Fase C):** `typography`, `spacing`, `radius`,
komponen lain, `states`, `transitions`, `animations`, `reducedMotion`. Layout kita `dp` + `a.scale`,
tidak semua konstanta `kPad/kBarH` runtime. **CSS penuh (selector cascade, flexbox, grid, `@media`,
`@font-face`, `calc`) tidak didukung.** Ini CSS-lite, bukan CSS HTML.

## Warna
`#RRGGBB`, `#RRGGBBAA`, `[r,g,b,a]`, atau token semantic (`"primary"`, `"surface"`, ...) pada tempat
yang didukung; diselesaikan setelah tema. Nilai `nan`/inf ditolak; warna di-clamp 0..255.

## Struktur

```jsonc
{
  "schemaVersion": 1,
  "theme": { "default": "light", "light": { "...gfx::Theme keys...": "..." }, "dark": { } },
  "typography": { "glyphH": 18, "scale": 1.0, "bold": true },
  "spacing": { "kPad": 12, "kRowH": 48, "kBarH": 76, "kTopInset": 24 },
  "radius": { "button": 8, "card": 8, "dialog": 12, "field": 6, "fab": 26 },
  "components": {
    "button": {}, "button.secondary": {}, "card": {}, "field": {}, "dialog": {},
    "fab": {}, "toast": {}, "treeRow": {}, "mapLegend": {}, "tagIcon": {}, "scrim": {}
  },
  "states": { "pressed": {}, "selected": {}, "disabled": {} },
  "transitions": { "default": { "durationMs": 150, "delayMs": 0, "easing": "ease-in-out" } },
  "animations": { "name": { /* Animation */ } },
  "reducedMotion": false
}
```

### ComponentStyle
`bg`, `fg`, `border`, `borderW`, `radius`, `padding`, `margin`, `minTouch`, `size`, `opacity` (0..1),
`bold`, `transition`, `durationMs`. `-1`/absent = inherit.

## Animasi (CSS-like; `main.hpp`, Fase C wiring)

Tidak ada CSS animation runtime penuh; kita punya struktur + easing + sampling.

- **transition**: `{ durationMs, delayMs, easing }`. `style::transition`.
- **animations**: nama → `Animation`:
  `{ durationMs, delayMs, iterationCount (n | "infinite" -> -1), direction/reverse, alternate,
     easing, keyframes: [ { "at": 0..1, "opacity","scale","translateX","translateY","rotation","bg","fg" } ] }`.
- **easing**: `linear`, `ease`, `ease-in`, `ease-out`, `ease-in-out`, `cubic-bezier(x1,y1,x2,y2)`, `steps`.
- `style::ease(name, t)`, `style::sample(anim, nowMs, out, reducedMotion)`, `style::findAnimation`.
- **states**: `pressed` / `selected` / `disabled`.
- **reducedMotion**: `true` → `sample` tidak mengaktifkan animasi.
- **Fase C (sudah wired)**: `applyTree` di `renderFrame` + `applyComponent`, animation by `n.id`,
  `reducedMotion`, **spacing** `kPad/kRowH/kBarH/kTopInset` runtime, FPS loop. Animasi = opacity+bg/fg;
  `scale/translate/rotation` tersedia di `AnimatedStyle` tapi renderer belum transform node. Bukan CSS penuh.

## Loading
`app::readAssetBytes("style.json")`; `style::loadStyleJson`; `style::loadFile`. Presedensi:
**compiled default < app/assets/style.json < user file < runtime**. Tidak ada eksekusi.
