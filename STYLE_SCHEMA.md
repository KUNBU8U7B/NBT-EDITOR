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
tidak semua konstanta `kPad/kBarH` runtime. **CSS penuh (selector cascade penuh, flexbox, grid, `@media`,
`@font-face`, `calc`, `@import`, shorthand kompleks) tidak didukung.** Ini **CSS-lite**, bukan CSS HTML.
Tetap **JSON**; tidak ada kode yang dieksekusi. Lihat bagian **Sintaks CSS-lite** di bawah.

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


## Sintaks CSS-lite (nama properti mirip CSS; tetap JSON, no eval)

Stylesheet tetap **JSON**, bukan file `.css`, dan **tidak ada kode**. Nama properti kanonis dipertahankan;
**alias bergaya CSS diterima** (nama kanonis didahulukan bila keduanya ada). Tidak ada cascade/selector penuh.

### Alias properti komponen (`parseComponent`, juga dalam `@keyframes`)

| Canonical | Alias CSS yang diterima |
|---|---|
| `bg` | `background`, `background-color` |
| `fg` | `color`, `foreground` |
| `border` | `border-color` |
| `borderW` | `border-width` |
| `radius` | `border-radius` |
| `padding` | `pad` |
| `margin` | `margin` |
| `minTouch` | `min-touch` |
| `size` | `width` |
| `opacity` | `opacity` (0..1, di-clamp) |
| `bold` | `font-weight` (`bool`, `bold`/`bolder`, `normal`/`lighter`, angka >=600 -> bold) |
| `transition` | `transition` |
| `durationMs` | `transition-duration`, `duration` |
| `@keyframes` (animation) | `animations` |

Warna tetap `#RRGGBB`, `#RRGGBBAA`, `[r,g,b(,a)]`, atau token semantic (`primary`,`surface`,...); tidak ada
CSS named-color penuh. (`nan`/inf ditolak; clamp 0..255.)

### Animasi `@keyframes`-like

```jsonc
// kedua nama diterima; kanonis `animations` didahulukan:
"@keyframes": {                       // atau "animations"
  "fade-in": {
    "durationMs": 200, "animation-duration": 200,    // salah satu (durationMs didahulukan)
    "easing": "ease-out", "animation-timing-function": "ease-out",
    "animation-delay": 0, "delayMs": 0,
    "animation-iteration-count": "infinite", "iterationCount": -1,
    "animation-direction": "alternate",              // normal|reverse|alternate|alternate-reverse
    "keyframes": [                                   // ARRAY (flat), bukan object-form CSS
      { "at": 0, "opacity": 0 },
      { "offset": "50%", "opacity": 0.5 },           // offset numeric 0..1 atau "NN%"
      { "at": 1, "opacity": 1, "translate-x": 0 },
      { "from": 0, "opacity": 0 },                   // marker `from`=0 (pada elemen flat)
      { "to": 1, "opacity": 1 }                      // marker `to`=1
    ]
  }
}
```

- Keyframe **`keyframes` adalah ARRAY flat** (bukan object-form `from{}`/`to{}` CSS). Selektor: `at` (0..1)
  atau `offset`, atau marker `from`=0 / `to`=1, atau string `"NN%"`. Di-clamp 0..1, di-sort. (Object-form CSS
  `@keyframes name { from{} to{} NN%{} }` **tidak** didukung; `@keyframes` di sini = alias `animations`.)
- Properti keyframe: `opacity`, `scale`, `translateX`/`translate-x`/`x`, `translateY`/`translate-y`/`y`,
  `rotation`/`rotate`, `bg`/`background`/`background-color`, `fg`/`color`. `n.rotation` **disimpan tapi tidak
  digambar** (CSS-lite bukan CSS penuh); `n.transition`/`n.durationMs` sampling sebagian.
- `animation-direction`: `normal`/`reverse`/`alternate`/`alternate-reverse` (-> `reverse` + `alternate`).
- `iterationCount`/`animation-iteration-count`: angka atau `"infinite"`.
- `n.rotation` **disimpan tapi tidak digambar**; `n.opacity` clamp+alpha; `n.transition`/`n.durationMs`
  terparsing sebagian; **CSS-lite bukan CSS penuh** (lihat known limits di badan dokumen).
