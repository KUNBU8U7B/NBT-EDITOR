// main.hpp — Stylesheet + animation adapter (Fase B).
//
// Tidak ada HTML/CSS sungguhan. Ini adapter data->style di atas renderer
// native kita (gfx::Canvas + ui::Node). Style file adalah DATA, tidak ada kode
// yang dieksekusi (tidak ada eval). Defaults compiled; file kosong = app
// identik seperti sebelumnya. CSS-LITE, bukan CSS penuh: no cascade/selector
// penuh, flexbox/grid, @media, @font-face, calc.
//
// Format utama: JSON-lite `style.json`. Lihat app/assets/style.json.
// Sintaks properti **mirip CSS**: nama kanonis + alias CSS diterima
// (mis. `background-color`->bg, `color`->fg, `border-width`->borderW,
// `border-radius`->radius, `padding`, `margin`, `opacity`, `font-weight`,
// `transition`, `transition-duration`->durationMs); `animations` atau
// `@keyframes`; keyframe `at`/`offset`/`from`/`to`/`NN%`; properti keyframe
// CSS (`background-color`,`color`,`translate-x/y`,`rotate`,...). Tetap JSON,
// tidak ada kode.
//
//   #include "main.hpp"  (setelah gfx::Theme + ui::Node terdefinisi)
//
// API utama:
//   style::Sheet sheet;
//   style::loadJson(sheet, jsonText);     // aman, defaults dipertahankan
//   style::loadFile(sheet, path);         // dari file
//   style::loadAsset(sheet, name);        // dari app/assets
//   style::applyTheme(theme, sheet, dark);// isi gfx::Theme
//   style::applyComponent(node, comp);    // bg/fg/border/radius/opacity...
//   style::resolveColor(sheet, token);    // semantic token / #RRGGBB / [r,g,b,a]
//   style::ease(easing, t);               // easing untuk animasi
//   style::sample(anim, nowMs, out);      // keyframe sampling (Fase C ready)
//
#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <initializer_list>
#include <fstream>
#include <sstream>

namespace style {

// ---- Colour ----------------------------------------------------------------
struct Color { uint8_t r = 0, g = 0, b = 0, a = 255; };
inline Color rgb(uint8_t r, uint8_t g, uint8_t b) { return {r, g, b, 255}; }
inline Color rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a) { return {r, g, b, a}; }

inline bool parseHexColor(const std::string& s, Color& out) {
    std::string h = s;
    if (!h.empty() && h[0] == '#') h = h.substr(1);
    if (h.size() != 6 && h.size() != 8) return false;
    auto hex = [&](size_t i) -> int {
        char c = h[i];
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    int v[8] = {0};
    for (size_t i = 0; i < h.size(); ++i) { v[i] = hex(i); if (v[i] < 0) return false; }
    out.r = (uint8_t)(v[0] * 16 + v[1]);
    out.g = (uint8_t)(v[2] * 16 + v[3]);
    out.b = (uint8_t)(v[4] * 16 + v[5]);
    out.a = h.size() == 8 ? (uint8_t)(v[6] * 16 + v[7]) : 255;
    return true;
}

// ---- Minimal safe JSON -----------------------------------------------------
// Subset: object/array/string/number/bool/null. No comments. Robust to junk;
// never throws, never executes. Numbers validated (no NaN/Inf). Depth capped.
struct Json {
    enum Type { Null, Bool, Num, Str, Arr, Obj } type = Null;
    bool boolean = false;
    double num = 0;
    std::string str;
    std::vector<Json> arr;
    std::vector<std::pair<std::string, Json>> obj;
    const Json* find(const std::string& key) const {
        if (type != Obj) return nullptr;
        for (auto& kv : obj) if (kv.first == key) return &kv.second;
        return nullptr;
    }
};

struct JsonParser {
    const char* p;
    const char* end;
    int depth = 0;

    explicit JsonParser(const std::string& s) : p(s.data()), end(s.data() + s.size()) {}

    void ws() { while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) ++p; }
    bool parse(Json& out) { ws(); return value(out, 0); }

    bool value(Json& out, int d) {
        if (d > 64 || p >= end) return false;
        ws();
        if (p >= end) return false;
        char c = *p;
        if (c == '{') return object(out, d);
        if (c == '[') return array(out, d);
        if (c == '"') { out.type = Json::Str; return string(out.str); }
        if (c == 't') { if (match("true")) { out.type = Json::Bool; out.boolean = true; return true; } return false; }
        if (c == 'f') { if (match("false")) { out.type = Json::Bool; out.boolean = false; return true; } return false; }
        if (c == 'n') { if (match("null")) { out.type = Json::Null; return true; } return false; }
        return number(out);
    }

    bool match(const char* word) {
        size_t n = std::strlen(word);
        if ((size_t)(end - p) < n) return false;
        for (size_t i = 0; i < n; ++i) if (p[i] != word[i]) return false;
        p += n; return true;
    }

    bool string(std::string& out) {
        if (p >= end || *p != '"') return false;
        ++p; out.clear();
        while (p < end) {
            char c = *p++;
            if (c == '"') return true;
            if (c == '\\') {
                if (p >= end) return false;
                char e = *p++;
                switch (e) {
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case 'u': {
                        if (end - p < 4) return false;
                        int cp = 0;
                        for (int i = 0; i < 4; ++i) {
                            char h = *p++; cp *= 16;
                            if (h >= '0' && h <= '9') cp += h - '0';
                            else if (h >= 'a' && h <= 'f') cp += h - 'a' + 10;
                            else if (h >= 'A' && h <= 'F') cp += h - 'A' + 10;
                            else return false;
                        }
                        // UTF-8 encode (basic BMP; surrogate pairs -> '?')
                        if (cp >= 0xD800 && cp <= 0xDFFF) cp = '?';
                        if (cp < 0x80) out += (char)cp;
                        else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
                        else { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
                        break; }
                    default: return false;
                }
            } else {
                if ((unsigned char)c < 0x20) return false;  // kontrol tak diizinkan
                out += c;
            }
            if (out.size() > (1u << 20)) return false;       // string terlalu panjang
        }
        return false;
    }

    bool number(Json& out) {
        const char* start = p;
        if (p < end && (*p == '-' || *p == '+')) ++p;
        bool digits = false;
        while (p < end && std::isdigit((unsigned char)*p)) { ++p; digits = true; }
        if (p < end && *p == '.') { ++p; while (p < end && std::isdigit((unsigned char)*p)) { ++p; digits = true; } }
        if (p < end && (*p == 'e' || *p == 'E')) { ++p; if (p < end && (*p == '-' || *p == '+')) ++p;
            while (p < end && std::isdigit((unsigned char)*p)) { ++p; digits = true; } }
        if (!digits) return false;
        std::string num(start, p);
        char* endp = nullptr;
        double v = std::strtod(num.c_str(), &endp);
        if (!endp || *endp != 0) return false;
        if (!std::isfinite(v)) return false;                 // tolak nan/inf
        out.type = Json::Num; out.num = v; return true;
    }

    bool object(Json& out, int d) {
        if (p >= end || *p != '{') return false;
        ++p; out.type = Json::Obj; out.obj.clear();
        ws();
        if (p < end && *p == '}') { ++p; return true; }
        size_t guard = 0;
        while (p < end) {
            if (++guard > 200000) return false;
            ws(); std::string key; if (!string(key)) return false;
            ws(); if (p >= end || *p != ':') return false; ++p;
            Json child; if (!value(child, d + 1)) return false;
            out.obj.emplace_back(std::move(key), std::move(child));
            ws();
            if (p < end && *p == ',') { ++p; continue; }
            if (p < end && *p == '}') { ++p; return true; }
            return false;
        }
        return false;
    }

    bool array(Json& out, int d) {
        if (p >= end || *p != '[') return false;
        ++p; out.type = Json::Arr; out.arr.clear();
        ws();
        if (p < end && *p == ']') { ++p; return true; }
        size_t guard = 0;
        while (p < end) {
            if (++guard > 1000000) return false;
            Json child; if (!value(child, d + 1)) return false;
            out.arr.push_back(std::move(child));
            ws();
            if (p < end && *p == ',') { ++p; continue; }
            if (p < end && *p == ']') { ++p; return true; }
            return false;
        }
        return false;
    }
};

inline bool parseJson(const std::string& text, Json& out) {
    JsonParser p(text);
    return p.parse(out);
}

// ---- Style model -----------------------------------------------------------
struct ComponentStyle {
    bool set = false;
    // Color token / hex / raw. has* = apakah di-override.
    Color bg = rgba(0, 0, 0, 0), fg = rgba(0, 0, 0, 0), border = rgba(0, 0, 0, 0);
    std::string bgToken, fgToken, borderToken;   // semantic token resolved at apply time
    bool hasBg = false, hasFg = false, hasBorder = false;
    int radius = -1;        // px/dp; -1 = inherit
    int padding = -1;
    int margin = -1;
    int borderW = -1;
    int minTouch = -1;
    int size = -1;          // mis. FAB/icon size
    double opacity = -1;    // 0..1; -1 = inherit
    bool bold = false; bool hasBold = false;
    // animasi (Fase C ready; tidak wajib)
    std::string transition; // nama transition/animation
    int durationMs = -1;
};

struct Keyframe {
    double at = 0;                    // 0..1
    bool hasOpacity = false; double opacity = 1;
    bool hasScale = false;    double scale = 1;
    bool hasTx = false;       double tx = 0;   // translateX dp
    bool hasTy = false;       double ty = 0;
    bool hasRotation = false; double rotation = 0;
    bool hasBg = false;       Color bg = rgb(0, 0, 0);
    bool hasFg = false;       Color fg = rgb(0, 0, 0);
};

struct Animation {
    std::string name;
    int durationMs = 200;
    int delayMs = 0;
    int iterationCount = 1;      // -1 = infinite
    bool reverse = false;        // direction
    bool alternate = false;
    std::string easing = "ease-in-out";
    std::vector<Keyframe> keyframes;
};

struct Transition {
    int durationMs = 150;
    int delayMs = 0;
    std::string easing = "ease-in-out";
};

struct Sheet {
    int schemaVersion = 1;

    // theme (mirror gfx::Theme fields)
    bool hasTheme = false;
    bool hasLight = false, hasDark = false;

    // Typography
    int glyphH = -1;             // -1 = keep
    double fontScale = -1;
    bool boldEnabled = true;

    // Spacing
    int kPad = -1, kRowH = -1, kBarH = -1, kTopInset = -1;

    // Radius
    int radiusButton = -1, radiusCard = -1, radiusDialog = -1, radiusField = -1, radiusFab = -1;

    ComponentStyle button, buttonSecondary, card, field, dialog, fab, toast, treeRow, mapLegend, tagIcon, scrim;
    ComponentStyle pressed, selected, disabled;   // states

    std::vector<Animation> animations;
    Transition transition;                         // default
    bool reducedMotion = false;
};

// Theme token names (semantic) + raw colors. Names resolved against gfx::Theme
// by applyTheme; here we keep parsed raw + token names unresolved.
struct ThemeSet {
    bool set = false;
    std::vector<std::pair<std::string, Color>> colors;   // e.g. {"primary", ...}
    const Color* find(const std::string& name) const {
        for (auto& kv : colors) if (kv.first == name) return &kv.second;
        return nullptr;
    }
};

// full sheet incl. theme sets
struct StyleSheet : Sheet {
    ThemeSet light, dark;
    std::string defaultTheme = "light";
};

// ---- parsing helpers -------------------------------------------------------
inline bool readInt(const Json& j, const char* key, int& out) {
    if (auto* v = j.find(key)) if (v->type == Json::Num) {
        double d = v->num;
        if (!std::isfinite(d)) return false;
        if (d > 2147483000.0) { d = 2147483000.0; }
        if (d < -2147483000.0) { d = -2147483000.0; }
        out = (int)d; return true;
    }
    return false;
}
inline bool readDouble(const Json& j, const char* key, double& out) {
    if (auto* v = j.find(key)) if (v->type == Json::Num) { out = v->num; return true; }
    return false;
}
inline bool readBool(const Json& j, const char* key, bool& out) {
    if (auto* v = j.find(key)) if (v->type == Json::Bool) { out = v->boolean; return true; }
    return false;
}
inline bool readStr(const Json& j, const char* key, std::string& out) {
    if (auto* v = j.find(key)) if (v->type == Json::Str) { out = v->str; return true; }
    return false;
}

// ---- CSS-syntax naming (CSS-lite): canonical key first, then CSS aliases ----
inline bool parseColor(const Json& j, Color& out);   // defined below
// Stylesheet stays JSON data; we only accept extra CSS-style property names.
inline const Json* findKey(const Json& j, std::initializer_list<const char*> keys) {
    for (const char* k : keys) if (auto* v = j.find(k)) return v;
    return nullptr;
}
inline bool readIntKeys(const Json& j, std::initializer_list<const char*> keys, int& out) {
    if (auto* v = findKey(j, keys)) if (v->type == Json::Num) {
        double d = v->num;
        if (!std::isfinite(d)) return false;
        if (d > 2147483000.0) { d = 2147483000.0; }
        if (d < -2147483000.0) { d = -2147483000.0; }
        out = (int)d; return true;
    }
    return false;
}
inline bool readDoubleKeys(const Json& j, std::initializer_list<const char*> keys, double& out) {
    if (auto* v = findKey(j, keys)) if (v->type == Json::Num) { out = v->num; return true; }
    return false;
}
inline bool readStrKeys(const Json& j, std::initializer_list<const char*> keys, std::string& out) {
    if (auto* v = findKey(j, keys)) if (v->type == Json::Str) { out = v->str; return true; }
    return false;
}
inline bool readColorKeys(const Json& j, std::initializer_list<const char*> keys, Color& out) {
    if (auto* v = findKey(j, keys)) return parseColor(*v, out);
    return false;
}
// `bold`, `font-weight`, or CSS weights. number>=600 / 'bold'/'bolder' -> true.
inline bool readBoldKeys(const Json& j, std::initializer_list<const char*> keys, bool& out, bool& present) {
    const Json* v = findKey(j, keys); present = (v != nullptr);
    if (!v) return false;
    if (v->type == Json::Bool) { out = v->boolean; return true; }
    if (v->type == Json::Num)  { out = v->num >= 600; return true; }
    if (v->type == Json::Str) {
        if (v->str == "bold" || v->str == "bolder") { out = true; return true; }
        if (v->str == "normal" || v->str == "lighter") { out = false; return true; }
    }
    return false;
}

// Color parse: "#RRGGBB"/"#RRGGBBAA"/"[r,g,b(,a)]". Token names left to caller.
inline bool parseColor(const Json& j, Color& out) {
    if (j.type == Json::Str) return parseHexColor(j.str, out);
    if (j.type == Json::Arr && j.arr.size() >= 3) {
        auto byteAt = [&](size_t i, uint8_t def) -> uint8_t {
            if (i >= j.arr.size() || j.arr[i].type != Json::Num) return def;
            int v = (int)j.arr[i].num; if (v < 0) v = 0; if (v > 255) v = 255; return (uint8_t)v;
        };
        out.r = byteAt(0, 0); out.g = byteAt(1, 0); out.b = byteAt(2, 0); out.a = byteAt(3, 255);
        return true;
    }
    return false;
}

// Read a color field; store raw Color. Semantic token names are NOT parsed
// here; keep `name` variant via separate readColorToken.
inline bool readColorField(const Json& j, const char* key, Color& out) {
    if (auto* v = j.find(key)) return parseColor(*v, out);
    return false;
}

inline void parseComponent(const Json& j, ComponentStyle& c) {
    if (j.type != Json::Obj) return;
    c.set = true;
    Color tmp;
    // bg/fg/border bisa token string atau warna mentah. Token diselesaikan di
    // apply time; di sini simpan raw bila bisa, else tandai token.
    // CSS-lite aliases accepted alongside canonical names (no cascade/eval).
    //   background|background-color -> bg ; color -> fg ; border-color -> border
    if (auto* v = findKey(j, {"bg", "background", "background-color"})) {
        if (parseColor(*v, tmp)) { c.bg = tmp; c.hasBg = true; }
        else if (v->type == Json::Str) { c.bgToken = v->str; c.hasBg = true; }
    }
    if (auto* v = findKey(j, {"fg", "color", "foreground"})) {
        if (parseColor(*v, tmp)) { c.fg = tmp; c.hasFg = true; }
        else if (v->type == Json::Str) { c.fgToken = v->str; c.hasFg = true; }
    }
    if (auto* v = findKey(j, {"border", "border-color"})) {
        if (parseColor(*v, tmp)) { c.border = tmp; c.hasBorder = true; }
        else if (v->type == Json::Str) { c.borderToken = v->str; c.hasBorder = true; }
    }
    readIntKeys(j, {"radius", "border-radius"}, c.radius);
    readIntKeys(j, {"padding", "pad"}, c.padding);
    readIntKeys(j, {"margin"}, c.margin);
    readIntKeys(j, {"borderW", "border-width"}, c.borderW);
    readIntKeys(j, {"minTouch", "min-touch"}, c.minTouch);
    readIntKeys(j, {"size", "width"}, c.size);
    readIntKeys(j, {"durationMs", "transition-duration", "duration"}, c.durationMs);
    readDoubleKeys(j, {"opacity"}, c.opacity);
    readStrKeys(j, {"transition"}, c.transition);
    { bool b=false,present=false; readBoldKeys(j, {"bold","font-weight"}, b, present); if (present) { c.bold=b; c.hasBold=true; } }
}

// ---- load ------------------------------------------------------------------
inline bool loadJson(StyleSheet& sheet, const std::string& text) {
    Json root;
    if (!parseJson(text, root) || root.type != Json::Obj) return false;
    // Best-effort: invalid fields ignored; defaults preserved. Never throw.
    readInt(root, "schemaVersion", sheet.schemaVersion);

    if (auto* th = root.find("theme")) {
        sheet.hasTheme = true;
        readStr(*th, "default", sheet.defaultTheme);
        auto parseSet = [&](const char* key, ThemeSet& ts) {
            if (auto* set = th->find(key)) {
                ts.set = true;
                if (set->type == Json::Obj)
                    for (auto& kv : set->obj) { Color c; if (parseColor(kv.second, c))
                        ts.colors.emplace_back(kv.first, c); }
            }
        };
        parseSet("light", sheet.light);
        parseSet("dark", sheet.dark);
        sheet.hasLight = sheet.light.set; sheet.hasDark = sheet.dark.set;
    }

    if (auto* ty = root.find("typography")) {
        readInt(*ty, "glyphH", sheet.glyphH);
        readDouble(*ty, "scale", sheet.fontScale);
        readBool(*ty, "bold", sheet.boldEnabled);
    }
    if (auto* sp = root.find("spacing")) {
        readInt(*sp, "kPad", sheet.kPad);
        readInt(*sp, "kRowH", sheet.kRowH);
        readInt(*sp, "kBarH", sheet.kBarH);
        readInt(*sp, "kTopInset", sheet.kTopInset);
    }
    if (auto* r = root.find("radius")) {
        readInt(*r, "button", sheet.radiusButton);
        readInt(*r, "card", sheet.radiusCard);
        readInt(*r, "dialog", sheet.radiusDialog);
        readInt(*r, "field", sheet.radiusField);
        readInt(*r, "fab", sheet.radiusFab);
    }
    if (auto* c = root.find("components")) {
        if (auto* v = c->find("button")) parseComponent(*v, sheet.button);
        if (auto* v = c->find("button.secondary")) parseComponent(*v, sheet.buttonSecondary);
        if (auto* v = c->find("card")) parseComponent(*v, sheet.card);
        if (auto* v = c->find("field")) parseComponent(*v, sheet.field);
        if (auto* v = c->find("dialog")) parseComponent(*v, sheet.dialog);
        if (auto* v = c->find("fab")) parseComponent(*v, sheet.fab);
        if (auto* v = c->find("toast")) parseComponent(*v, sheet.toast);
        if (auto* v = c->find("treeRow")) parseComponent(*v, sheet.treeRow);
        if (auto* v = c->find("mapLegend")) parseComponent(*v, sheet.mapLegend);
        if (auto* v = c->find("tagIcon")) parseComponent(*v, sheet.tagIcon);
        if (auto* v = c->find("scrim")) parseComponent(*v, sheet.scrim);
    }
    if (auto* st = root.find("states")) {
        if (auto* v = st->find("pressed")) parseComponent(*v, sheet.pressed);
        if (auto* v = st->find("selected")) parseComponent(*v, sheet.selected);
        if (auto* v = st->find("disabled")) parseComponent(*v, sheet.disabled);
    }
    readBool(root, "reducedMotion", sheet.reducedMotion);

    // animations (Fase C ready): name -> keyframes. Tidak dieksekusi kode.
    // CSS-lite: accept `animations` or `@keyframes`; CSS prop names inside.
    if (auto* an = findKey(root, {"animations", "@keyframes"})) if (an->type == Json::Obj) {
        for (auto& kv : an->obj) {
            Animation a; a.name = kv.first;
            const Json& j = kv.second;
            readIntKeys(j, {"durationMs", "animation-duration", "duration"}, a.durationMs);
            readIntKeys(j, {"delayMs", "animation-delay", "delay"}, a.delayMs);
            readIntKeys(j, {"iterationCount", "animation-iteration-count"}, a.iterationCount);
            readStrKeys(j, {"easing", "animation-timing-function", "timing-function"}, a.easing);
            readBool(j, "reverse", a.reverse);
            readBool(j, "alternate", a.alternate);
            // CSS animation-direction
            if (auto* dir = findKey(j, {"direction", "animation-direction"})) if (dir->type == Json::Str) {
                if (dir->str == "reverse" || dir->str == "alternate-reverse") a.reverse = true;
                if (dir->str == "alternate" || dir->str == "alternate-reverse") a.alternate = true;
            }
            // "infinite" -> -1
            if (auto* ic = findKey(j, {"iterationCount", "animation-iteration-count"}))
                if (ic->type == Json::Str && ic->str == "infinite") a.iterationCount = -1;
            if (auto* kf = j.find("keyframes")) if (kf->type == Json::Arr) {
                for (auto& k : kf->arr) {
                    Keyframe key;
                    // CSS `at`, or keyframe selector `from`/`to`/"NN%", or `offset`.
                    key.at = 0;
                    // CSS-like keyframe selector: `at`, `offset`, or a string
                    // `from` / `to` / "NN%". `from`=0, `to`=1, clamped 0..1.
                    if (k.find("from")) key.at = 0;
                    else if (k.find("to")) key.at = 1;
                    else if (auto* atv = findKey(k, {"at", "offset"})) {
                        if (atv->type == Json::Num) key.at = atv->num;
                        else if (atv->type == Json::Str) {
                            if (atv->str == "from") key.at = 0;
                            else if (atv->str == "to") key.at = 1;
                            else if (!atv->str.empty() && atv->str.back() == '%')
                                key.at = std::atof(atv->str.c_str()) / 100.0;
                        }
                    }
                    key.at = std::max(0.0, std::min(1.0, key.at));
                    const bool hasOpacity = findKey(k, {"opacity"}) != nullptr;
                    const bool hasScale = findKey(k, {"scale"}) != nullptr;
                    const bool hasTx = findKey(k, {"translateX", "translate-x", "x"}) != nullptr;
                    const bool hasTy = findKey(k, {"translateY", "translate-y", "y"}) != nullptr;
                    const bool hasRot = findKey(k, {"rotation", "rotate"}) != nullptr;
                    readDoubleKeys(k, {"opacity"}, key.opacity); key.hasOpacity = hasOpacity;
                    readDoubleKeys(k, {"scale"}, key.scale); key.hasScale = hasScale;
                    readDoubleKeys(k, {"translateX", "translate-x", "x"}, key.tx); key.hasTx = hasTx;
                    readDoubleKeys(k, {"translateY", "translate-y", "y"}, key.ty); key.hasTy = hasTy;
                    readDoubleKeys(k, {"rotation", "rotate"}, key.rotation); key.hasRotation = hasRot;
                    Color c;
                    if (readColorKeys(k, {"bg", "background", "background-color"}, c)) { key.bg = c; key.hasBg = true; }
                    if (readColorKeys(k, {"fg", "color", "foreground"}, c)) { key.fg = c; key.hasFg = true; }
                    a.keyframes.push_back(key);
                }
                std::sort(a.keyframes.begin(), a.keyframes.end(),
                          [](const Keyframe& l, const Keyframe& r) { return l.at < r.at; });
            }
            sheet.animations.push_back(std::move(a));
        }
    }
    if (auto* tr = root.find("transitions")) {
        if (auto* def = tr->find("default")) {
            readInt(*def, "durationMs", sheet.transition.durationMs);
            readInt(*def, "delayMs", sheet.transition.delayMs);
            readStr(*def, "easing", sheet.transition.easing);
        }
    }
    return true;
}

// load from string; on parse failure return false and keep sheet unchanged-ish
inline bool loadStyleJson(StyleSheet& sheet, const std::string& jsonText) {
    StyleSheet copy = sheet;
    if (!loadJson(copy, jsonText)) return false;
    sheet = copy; return true;
}

// ---- easing ----------------------------------------------------------------
inline double ease(const std::string& name, double t) {
    if (t <= 0) return 0;
    if (t >= 1) return 1;
    auto clamp01 = [](double x) { return x < 0 ? 0.0 : (x > 1 ? 1.0 : x); };
    if (name == "linear") return t;
    if (name == "ease-in") return t * t;
    if (name == "ease-out") { double u = 1 - t; return 1 - u * u; }
    if (name == "ease") return ease("ease-in-out", t);
    if (name == "ease-in-out") { return t < 0.5 ? 2 * t * t : 1 - (-2 * t + 2) * (-2 * t + 2) / 2; }
    if (name == "steps") { return std::floor(t * 4) / 4; }
    // cubic-bezier(x1,y1,x2,y2)
    if (name.rfind("cubic-bezier", 0) == 0) {
        double x1 = 0.42, y1 = 0, x2 = 0.58, y2 = 1;
        std::string args = name.substr(name.find('(') + 1);
        double vals[4] = {x1, y1, x2, y2}; int n = 0;
        const char* s = args.c_str(); char* e = nullptr;
        while (n < 4) { double v = std::strtod(s, &e); if (e == s) break; vals[n++] = v; s = e; if (*s == ',') ++s; }
        x1 = vals[0]; y1 = vals[1]; x2 = vals[2]; y2 = vals[3];
        // solve bezier x(t)=t for parameter via bisection, return y
        double lo = 0, hi = 1, u = t;
        for (int i = 0; i < 24; ++i) {
            u = (lo + hi) / 2;
            double bx = 3 * (1 - u) * (1 - u) * u * x1 + 3 * (1 - u) * u * u * x2 + u * u * u;
            if (bx < t) lo = u; else hi = u;
        }
        double by = 3 * (1 - u) * (1 - u) * u * y1 + 3 * (1 - u) * u * u * y2 + u * u * u;
        return clamp01(by);
    }
    return t;
}

// keyframe sampling -> style fields (Fase C). Fills `out`.
struct AnimatedStyle {
    bool active = false;
    double opacity = 1, scale = 1, tx = 0, ty = 0, rotation = 0;
    bool hasOpacity = false, hasScale = false, hasTx = false, hasTy = false, hasRotation = false;
    bool hasBg = false, hasFg = false; Color bg = rgb(0, 0, 0), fg = rgb(0, 0, 0);
};

inline Color lerpColor(Color a, Color b, double t) {
    auto L = [&](int x, int y) { return (uint8_t)std::lround(x + (y - x) * t); };
    return {L(a.r, b.r), L(a.g, b.g), L(a.b, b.b), L(a.a, b.a)};
}

inline void sample(const Animation& anim, int64_t nowMs, AnimatedStyle& out, bool reducedMotion) {
    out = AnimatedStyle{};
    if (reducedMotion || anim.keyframes.empty()) { out.active = false; return; }
    int64_t t = nowMs - anim.delayMs;
    if (t < 0) { out.active = false; return; }
    int64_t dur = anim.durationMs > 0 ? anim.durationMs : 1;
    int64_t cycle = t / dur;
    if (anim.iterationCount >= 0 && cycle >= anim.iterationCount) { out.active = false; return; }
    double local = (double)(t % dur) / (double)dur;
    bool rev = anim.reverse;
    if (anim.alternate && (cycle % 2 == 1)) rev = !rev;
    if (rev) local = 1.0 - local;
    double e = ease(anim.easing, local);

    // find surrounding keyframes
    const Keyframe* prev = &anim.keyframes.front();
    const Keyframe* next = &anim.keyframes.back();
    for (size_t i = 0; i + 1 < anim.keyframes.size(); ++i) {
        if (e >= anim.keyframes[i].at && e <= anim.keyframes[i + 1].at) {
            prev = &anim.keyframes[i]; next = &anim.keyframes[i + 1]; break;
        }
    }
    double span = next->at - prev->at;
    double kt = span > 1e-9 ? (e - prev->at) / span : 0;
    kt = std::max(0.0, std::min(1.0, kt));

    out.active = true;
    auto L = [&](bool hasA, double a, bool hasB, double b, double def) {
        bool a1 = hasA, b1 = hasB; double av = a1 ? a : def; double bv = b1 ? b : def;
        if (!a1 && !b1) return def;
        return av + (bv - av) * kt;
    };
    out.hasOpacity = prev->hasOpacity || next->hasOpacity;
    out.opacity = L(prev->hasOpacity, prev->opacity, next->hasOpacity, next->opacity, 1.0);
    out.hasScale = prev->hasScale || next->hasScale;
    out.scale = L(prev->hasScale, prev->scale, next->hasScale, next->scale, 1.0);
    out.hasTx = prev->hasTx || next->hasTx;
    out.tx = L(prev->hasTx, prev->tx, next->hasTx, next->tx, 0.0);
    out.hasTy = prev->hasTy || next->hasTy;
    out.ty = L(prev->hasTy, prev->ty, next->hasTy, next->ty, 0.0);
    out.hasRotation = prev->hasRotation || next->hasRotation;
    out.rotation = L(prev->hasRotation, prev->rotation, next->hasRotation, next->rotation, 0.0);
    out.hasBg = prev->hasBg || next->hasBg;
    out.hasFg = prev->hasFg || next->hasFg;
    if (out.hasBg) out.bg = lerpColor(prev->hasBg ? prev->bg : (next->hasBg ? next->bg : rgb(0,0,0)),
                                      next->hasBg ? next->bg : prev->bg, kt);
    if (out.hasFg) out.fg = lerpColor(prev->hasFg ? prev->fg : (next->hasFg ? next->fg : rgb(0,0,0)),
                                      next->hasFg ? next->fg : prev->fg, kt);
}

// ---- apply to renderer -----------------------------------------------------
// Convert style::Color -> gfx::Color. (gfx::Color is 4x uint8 too.)
inline gfx::Color toGfx(Color c) { return gfx::rgba(c.r, c.g, c.b, c.a); }

// Fill gfx::Theme from sheet. `base` keeps current values for unset fields.
inline void applyTheme(gfx::Theme& theme, const StyleSheet& sheet, bool dark) {
    const ThemeSet& set = dark ? sheet.dark : sheet.light;
    auto apply = [&](const char* name, gfx::Color& field) {
        if (const Color* c = set.find(name)) field = toGfx(*c);
    };
    if (!set.set) return;   // tidak ada override; biarkan base
    apply("primary", theme.primary);           apply("onPrimary", theme.onPrimary);
    apply("secondary", theme.secondary);       apply("background", theme.background);
    apply("surface", theme.surface);           apply("onSurface", theme.onSurface);
    apply("onSurfaceMuted", theme.onSurfaceMuted); apply("outline", theme.outline);
    apply("error", theme.error);               apply("errorContainer", theme.errorContainer);
    apply("success", theme.success);           apply("scrim", theme.scrim);
}

inline gfx::Color resolveThemeColor(const gfx::Theme* th, const std::string& name,
                                    const gfx::Color& fallback) {
    if (!th) return fallback;
    if (name == "primary") return th->primary;
    if (name == "onPrimary") return th->onPrimary;
    if (name == "secondary") return th->secondary;
    if (name == "background") return th->background;
    if (name == "surface") return th->surface;
    if (name == "onSurface") return th->onSurface;
    if (name == "onSurfaceMuted") return th->onSurfaceMuted;
    if (name == "outline") return th->outline;
    if (name == "error") return th->error;
    if (name == "errorContainer") return th->errorContainer;
    if (name == "success") return th->success;
    if (name == "scrim") return th->scrim;
    return fallback;
}

// Apply a component style onto a ui::Node. No CSS cascade; per-kind component
// applied after app building. Semantic color tokens resolve against gfx::Theme.
inline void applyComponent(ui::Node& n, const ComponentStyle& c, const gfx::Theme* th = nullptr) {
    if (!c.set) return;
    if (c.hasBg) n.bg = c.bgToken.empty() ? toGfx(c.bg) : resolveThemeColor(th, c.bgToken, n.bg);
    if (c.hasFg) n.fg = c.fgToken.empty() ? toGfx(c.fg) : resolveThemeColor(th, c.fgToken, n.fg);
    if (c.hasBorder) {
        n.border = c.borderToken.empty() ? toGfx(c.border) : resolveThemeColor(th, c.borderToken, n.border);
        if (c.borderW < 0) n.borderW = 1;
    }
    if (c.radius >= 0) n.radius = c.radius;
    if (c.borderW >= 0) n.borderW = c.borderW;
    if (c.padding >= 0) n.pad = c.padding;
    if (c.margin >= 0) n.margin = c.margin;
    if (c.minTouch >= 0) n.minTouch = c.minTouch;
    if (c.hasBold) n.bold = c.bold;
    if (!c.transition.empty()) n.transition = c.transition;
    if (c.durationMs >= 0) n.durationMs = c.durationMs;
    if (c.opacity >= 0) {
        // Clamp 0..1 (was unclamped -> `uint8_t(lround(op*255))` could WRAP,
        // e.g. opacity 1.5 -> alpha 127 = faded!). MULTIPLY alpha, don't
        // overwrite, and dim fg + bg + border together, not just ink.
        double op = c.opacity > 1.0 ? 1.0 : c.opacity;   // c.opacity already >= 0
        n.opacity = op;
        n.fg.a = (uint8_t)std::lround(n.fg.a * op);
        n.bg.a = (uint8_t)std::lround(n.bg.a * op);
        n.border.a = (uint8_t)std::lround(n.border.a * op);
    }
    // size is applied by kinds that support sizing when set; rect remains stable for hit-test.
}

inline const Animation* findAnimation(const StyleSheet& sheet, const std::string& name);   // forward

inline bool hasStyles(const StyleSheet& sheet) {
    return sheet.button.set || sheet.buttonSecondary.set || sheet.card.set ||
           sheet.field.set || sheet.dialog.set || sheet.fab.set || sheet.toast.set ||
           sheet.treeRow.set || sheet.mapLegend.set || sheet.tagIcon.set || sheet.scrim.set ||
           sheet.pressed.set || sheet.selected.set || sheet.disabled.set ||
           !sheet.animations.empty();
}

// Walk tree: apply per-kind component styles + animations by node id.
inline void applyTree(ui::Node& n, const StyleSheet& sheet, int64_t nowMs, const gfx::Theme& th) {
    if (!hasStyles(sheet)) return;   // default/empty stylesheet costs nothing
    if (!n.visible) return;          // no work for hidden subtrees
    const bool reduced = sheet.reducedMotion;
    const gfx::Theme* pth = &th;
    switch (n.kind) {
        case ui::Kind::Button:
            applyComponent(n, sheet.button, pth);
            if (n.selected) applyComponent(n, sheet.buttonSecondary, pth);
            break;
        case ui::Kind::Fab: applyComponent(n, sheet.fab, pth); break;
        case ui::Kind::Field:  applyComponent(n, sheet.field, pth); break;
        case ui::Kind::SearchField: applyComponent(n, sheet.field, pth); break;
        case ui::Kind::Checkbox: applyComponent(n, sheet.buttonSecondary, pth); break;
        case ui::Kind::TreeRow: applyComponent(n, sheet.treeRow, pth); break;
        case ui::Kind::Dialog: applyComponent(n, sheet.dialog, pth); break;
        case ui::Kind::Toast: applyComponent(n, sheet.toast, pth); break;
        case ui::Kind::IconTile:
        case ui::Kind::ImageTile: applyComponent(n, sheet.tagIcon, pth); break;
        case ui::Kind::MapView: applyComponent(n, sheet.mapLegend, pth); break;
        case ui::Kind::Panel:
        case ui::Kind::List:
        case ui::Kind::Row:
        case ui::Kind::Column:
            applyComponent(n, sheet.card, pth);
            if (n.kind == ui::Kind::Panel && n.action == 0 && n.bg.a == 0) { /* no */ }
            break;
        default: break;
    }
    // `card` is broad; `scrim` for modal panels/buttons is handled by renderFrame when appending.
    // selected/checked states. `pressed` runtime set on touch-down.
    if (n.selected || n.checked) applyComponent(n, sheet.selected, pth);
    if (n.pressed) applyComponent(n, sheet.pressed, pth);
    if (!n.enabled) applyComponent(n, sheet.disabled, pth);

    // animation bound by node id == animation name. `n.opacity` set here.
    if (!n.id.empty() && !sheet.animations.empty()) {
        if (const Animation* anim = findAnimation(sheet, n.id)) {
            AnimatedStyle st; sample(*anim, nowMs, st, reduced);
            if (st.active) {
                if (st.hasOpacity) {
                    n.opacity = std::max(0.0, std::min(1.0, st.opacity));
                    n.fg = gfx::rgba(n.fg.r, n.fg.g, n.fg.b,
                                     (uint8_t)std::lround(st.opacity * 255));
                }
                if (st.hasBg) n.bg = toGfx(st.bg);
                if (st.hasFg) n.fg = toGfx(st.fg);
                // Smooth renderer transforms. `n.rect` remains unchanged; hit-test
                // uses a transformed hit rect in `hitTestInteractiveClipped`.
                if (st.hasScale) n.scale = st.scale;
                if (st.hasTx) n.translateX = st.tx;
                if (st.hasTy) n.translateY = st.ty;
                if (st.hasRotation) n.rotation = st.rotation; // stored; rect painting is axis-aligned today
            }
        }
    }
    for (auto& k : n.kids) applyTree(k, sheet, nowMs, th);
}

inline const Animation* findAnimation(const StyleSheet& sheet, const std::string& name) {
    for (auto& a : sheet.animations) if (a.name == name) return &a;
    return nullptr;
}

// ---- load from file / asset ------------------------------------------------
inline bool loadFile(StyleSheet& sheet, const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::ostringstream ss; ss << f.rdbuf();
    return loadStyleJson(sheet, ss.str());
}

// Defined by host caller: read a text asset (e.g. app::readAssetBytes + decode).
// Default returns false; override in app namespace. Kept as hook to stay
// Android-free. (Not defined inline so app can provide its own.)
inline bool loadAssetText(const std::string&, std::string&) { return false; }

inline bool loadAsset(StyleSheet& sheet, const std::string& name) {
    std::string text;
    if (!loadAssetText(name, text)) return false;
    return loadStyleJson(sheet, text);
}

} // namespace style
