// [XCDE] UI string lookup: the embedded catalog generated from translations/ui/strings.tsv by
// tools/build/gen_ui_strings.py (ui_strings.h, on the build include path like the other GEN_INC headers).
// The catalog key is the English source string (the gettext msgid convention), so call sites read in English and
// a missing translation falls back to it. An empty cell in a locale column also falls back to English.
#pragma once
#include <stdio.h>
#include <string.h>

#include "../ui_locale.h"
#include "ui_strings.h"  // generated: xcde_ui_keys_msgid/ctx + xcde_ui_strings[lang][id] (lang 0 = English msgids)

static inline const char *xcde_ui_text_ctx(int lang, const char *msgid, const char *ctx) {
    if (!msgid) return "";
    if (!ctx) ctx = "";
    for (int attempt = 0; attempt < 2; attempt++) {
        int lo = 0, hi = XCDE_UI_STR_COUNT - 1;
        while (lo <= hi) {
            int mid = lo + (hi - lo) / 2;
            int cmp = strcmp(msgid, xcde_ui_keys_msgid[mid]);
            if (!cmp) cmp = strcmp(ctx, xcde_ui_keys_ctx[mid]);
            if (!cmp) {
                if (lang > 0 && lang < XCDE_UI_LANG_COUNT && xcde_ui_strings[lang][mid][0]) return xcde_ui_strings[lang][mid];
                return xcde_ui_strings[XCDE_UI_EN][mid][0] ? xcde_ui_strings[XCDE_UI_EN][mid] : msgid;
            }
            if (cmp < 0) hi = mid - 1; else lo = mid + 1;
        }
        if (!*ctx) break;  // (a context miss falls back to the context-free entry, then to the msgid itself)
        ctx = "";
    }
    return msgid;
}
static inline const char *xcde_ui_text(int lang, const char *msgid) { return xcde_ui_text_ctx(lang, msgid, ""); }
// Fill out[0..n) with the catalog strings for a borrowed English item list (combo entries kept in English in code).
static inline void xcde_ui_tr_array(int lang, const char *const *en_items, int n, const char **out) {
    for (int i = 0; i < n; i++) out[i] = xcde_ui_text(lang, en_items[i]);
}
static inline void xcde_ui_tr_array_ctx(int lang, const char *ctx, const char *const *en_items, int n, const char **out) {
    for (int i = 0; i < n; i++) out[i] = xcde_ui_text_ctx(lang, en_items[i], ctx);
}

// Glyph ranges (start,end pairs + 0) covering every code point used in lang's catalog column, for merging a
// fallback font whose predefined ImGui set does not fit (Chinese: SimplifiedCommon lacks Traditional-only
// characters, ChineseFull rasterizes ~21000 glyphs). Returns entries written incl. the terminator, or 0 if cap
// is too small or a code point exceeds 16 bits. `out` is caller-owned and must outlive the font atlas build.
static inline int xcde_ui_glyph_ranges_for_locale(int lang, unsigned short *out, int cap) {
    if (lang <= XCDE_UI_EN || lang >= XCDE_UI_LANG_COUNT || !out || cap < 1) return 0;
    static unsigned char seen[65536];
    memset(seen, 0, sizeof seen);
    for (int i = 0; i < XCDE_UI_STR_COUNT; i++) {
        const unsigned char *p = (const unsigned char *)xcde_ui_strings[lang][i];
        while (p && *p) {
            unsigned int cp = xcde_ui_utf8_next(&p);
            if (cp > 0xFFFF) { memset(seen, 0, sizeof seen); return 0; }
            if (cp) seen[cp] = 1;
        }
    }
    int ranges = 0;
    for (int cp = 1; cp < 65536; cp++) if (seen[cp] && !seen[cp - 1]) ranges++;
    if (2 * ranges + 1 > cap) { memset(seen, 0, sizeof seen); return 0; }
    int o = 0;
    for (int cp = 1; cp < 65536;) {
        if (!seen[cp]) { cp++; continue; }
        int start = cp;
        while (cp < 65536 && seen[cp]) cp++;
        out[o++] = (unsigned short)start;
        out[o++] = (unsigned short)(cp - 1);
    }
    memset(seen, 0, sizeof seen);
    out[o++] = 0;
    return o;
}

// Dear ImGui's stb_truetype rasterizer only handles TrueType (glyf-outline) fonts, not CFF/OTF (e.g. Noto CJK):
// font fallback candidates are checked with this before loading, so a CFF file is skipped instead of failing.
static inline int xcde_ui_font_table_tag(const unsigned char *dir, int num_tables, const char tag[4]) {
    for (int i = 0; i < num_tables; i++)
        if (!memcmp(dir + i * 16, tag, 4)) return 1;
    return 0;
}
static inline bool xcde_ui_font_is_truetype(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    unsigned char head[4096];  // (sfnt header + table directory; a face has at most a few dozen tables)
    bool ok = false;
    size_t got = fread(head, 1, sizeof head, f);
    if (got >= 12) {
        long face_off = 0;
        if (!memcmp(head, "ttcf", 4)) {  // (a collection: check the first face)
            face_off = ((long)head[12] << 24) | (head[13] << 16) | (head[14] << 8) | head[15];
            size_t at = 0;
            if (face_off > 0 && fseek(f, face_off, SEEK_SET) == 0) at = fread(head, 1, sizeof head, f);
            got = at;
        } else if (memcmp(head, "\0\1\0\0", 4)) got = 0;  // (not TrueType/OpenType: "OTTO" would be CFF)
        if (got >= 12) {
            int num_tables = (head[4] << 8) | head[5];
            ok = num_tables > 0 && num_tables <= 256 && (size_t)(12 + num_tables * 16) <= got &&
                 xcde_ui_font_table_tag(head + 12, num_tables, "glyf") &&
                 !xcde_ui_font_table_tag(head + 12, num_tables, "CFF ");
        }
    }
    fclose(f);
    return ok;
}
