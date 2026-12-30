/* Isolated Zero-FP, Division-Free, Zero-Malloc PT-BR Post-OCR Dehyphenator & AO90 Engine (ZND-21) */
#include "dehyphen_ao90.h"

/* Compact static prefix automaton table (41 public statutory AO90 Base XVI Portuguese prefixes,
 * strictly sorted by unsigned UTF-8 byte order for O(log M) binary search).
 * kind:
 *   1 = vowel-ending productive prefix (keep hyphen before 'h' or identical base vowel; double 'r'/'s'; else join)
 *   2 = r-ending prefix (hiper-, inter-, super-: keep before 'h' or 'r'; else join)
 *   3 = sub- (keep before 'b', 'h', or 'r'; else join)
 *   4 = tonic accented or autonomous stem (ex-, sem-, vice-, além-, aquém-, recém-, pós-, pré-, pró-, guarda-, porta-, beija-: always keep hyphen;
 *       unstressed unaccented pre-/pro-/pos- are NOT in kind 4, so "pro-\nmover" joins cleanly to "promover").
 */
typedef struct {
    const char *pref;
    uint8_t     len;
    uint8_t     kind;
} ao90_pref_t;

static const ao90_pref_t AO90_PREFIXES[] = {
    {"aero",          4, 1},
    {"agro",          4, 1},
    {"al\xC3\xA9m",   5, 4}, /* além- */
    {"ante",          4, 1},
    {"anti",          4, 1},
    {"aqu\xC3\xA9m",  6, 4}, /* aquém- */
    {"arqui",         5, 1},
    {"auto",          4, 1},
    {"beija",         5, 4},
    {"contra",        6, 1},
    {"eletro",        6, 1},
    {"ex",            2, 4},
    {"extra",         5, 1},
    {"guarda",        6, 4},
    {"hiper",         5, 2},
    {"infra",         5, 1},
    {"inter",         5, 2},
    {"intra",         5, 1},
    {"macro",         5, 1},
    {"mega",          4, 1},
    {"micro",         5, 1},
    {"mini",          4, 1},
    {"multi",         5, 1},
    {"neo",           3, 1},
    {"porta",         5, 4},
    {"proto",         5, 1},
    {"pr\xC3\xA9",    4, 4}, /* pré- (tonic accented only) */
    {"pr\xC3\xB3",    4, 4}, /* pró- (tonic accented only) */
    {"pseudo",        6, 1},
    {"p\xC3\xB3s",    4, 4}, /* pós- (tonic accented only) */
    {"rec\xC3\xA9m",  6, 4}, /* recém- */
    {"retro",         5, 1},
    {"sem",           3, 4},
    {"semi",          4, 1},
    {"sobre",         5, 1},
    {"sub",           3, 3},
    {"super",         5, 2},
    {"supra",         5, 1},
    {"tele",          4, 1},
    {"ultra",         5, 1},
    {"vice",          4, 4}
};

static inline uint8_t to_lower_ascii(uint8_t c) {
    return (c >= 'A' && c <= 'Z') ? (uint8_t)(c + 32u) : c;
}

/* Decode 1-byte ASCII or 2-byte UTF-8 Latin-1 (0xC3 0x80..0xBF) Portuguese letter.
 * Returns 1 if letter (setting *out_base_ascii in 'a'..'z' and *out_step in {1,2}), else 0 (*out_step=1).
 */
static inline int decode_pt_letter(const uint8_t *s, size_t rem, uint8_t *out_base_ascii, size_t *out_step) {
    uint8_t c = s[0];
    if (c < 0x80u) {
        *out_step = 1u;
        uint8_t lo = (uint8_t)(c | 0x20u);
        if ((uint32_t)(lo - (uint8_t)'a') < 26u) {
            *out_base_ascii = lo;
            return 1;
        }
        return 0;
    }
    if (c == 0xC3u && rem >= 2u && ((s[1] & 0xC0u) == 0x80u)) {
        uint8_t b = (uint8_t)(s[1] | 0x20u); /* fold C3 80..9F -> C3 A0..BF */
        if (b >= 0xA0u && b <= 0xA3u) { *out_base_ascii = 'a'; *out_step = 2u; return 1; }
        if (b == 0xA7u)               { *out_base_ascii = 'c'; *out_step = 2u; return 1; }
        if (b >= 0xA8u && b <= 0xAAu) { *out_base_ascii = 'e'; *out_step = 2u; return 1; }
        if (b == 0xADu)               { *out_base_ascii = 'i'; *out_step = 2u; return 1; }
        if (b >= 0xB3u && b <= 0xB5u) { *out_base_ascii = 'o'; *out_step = 2u; return 1; }
        if (b == 0xBAu || b == 0xBCu) { *out_base_ascii = 'u'; *out_step = 2u; return 1; }
    }
    *out_step = 1u;
    return 0;
}

/* Case-insensitive UTF-8 comparison (folds ASCII A-Z and UTF-8 0xC3 0x80..0x9E) */
static inline int cmp_ci_utf8(const uint8_t *a, size_t alen, const char *b, size_t blen) {
    size_t i = 0u;
    size_t m = alen < blen ? alen : blen;
    while (i < m) {
        uint8_t ca = a[i];
        uint8_t cb = (uint8_t)b[i];
        if (ca >= 'A' && ca <= 'Z') ca = (uint8_t)(ca + 32u);
        else if (i > 0u && a[i - 1u] == 0xC3u && ca >= 0x80u && ca <= 0x9Eu && ca != 0x97u) {
            ca = (uint8_t)(ca + 0x20u);
        }
        if (ca != cb) return (int)ca - (int)cb;
        ++i;
    }
    if (alen < blen) return -1;
    if (alen > blen) return 1;
    return 0;
}

int ao90_is_open_prefix(const uint8_t *word, size_t len, uint8_t *out_last_vowel) {
    if (!word || len < 2u || len > 12u) return 0;
    size_t lo = 0u, hi = sizeof(AO90_PREFIXES) / sizeof(AO90_PREFIXES[0]);
    while (lo < hi) {
        size_t mid = lo + ((hi - lo) >> 1);
        int c = cmp_ci_utf8(word, len, AO90_PREFIXES[mid].pref, AO90_PREFIXES[mid].len);
        if (c == 0) {
            if (out_last_vowel) *out_last_vowel = to_lower_ascii(word[len - 1u]);
            return (int)AO90_PREFIXES[mid].kind;
        }
        if (c < 0) hi = mid;
        else lo = mid + 1u;
    }
    return 0;
}

static inline dh_action_t decide_from_r0(const uint8_t *left, size_t llen, uint8_t r0) {
    uint8_t last_ch = 0u;
    int kind = ao90_is_open_prefix(left, llen, &last_ch);
    if (kind == 4) return DH_ACTION_KEEP_HYPHEN;
    if (kind == 1) {
        if (r0 == 'h' || r0 == last_ch) return DH_ACTION_KEEP_HYPHEN;
        if (r0 == 'r' || r0 == 's') return DH_ACTION_DOUBLE_RS;
        return DH_ACTION_JOIN;
    }
    if (kind == 2) {
        if (r0 == 'h' || r0 == 'r') return DH_ACTION_KEEP_HYPHEN;
        return DH_ACTION_JOIN;
    }
    if (kind == 3) {
        if (r0 == 'b' || r0 == 'h' || r0 == 'r') return DH_ACTION_KEEP_HYPHEN;
        return DH_ACTION_JOIN;
    }
    return DH_ACTION_JOIN;
}

/* AO90 Base XVI deterministic hyphenation decision at OCR line break */
dh_action_t ao90_decide_linebreak(const uint8_t *left, size_t llen, const uint8_t *right, size_t rlen) {
    if (!left || !right || llen == 0u || rlen == 0u) return DH_ACTION_JOIN;
    uint8_t r0 = 0u;
    size_t rstep = 1u;
    if (!decode_pt_letter(right, rlen, &r0, &rstep)) return DH_ACTION_JOIN;
    return decide_from_r0(left, llen, r0);
}

size_t ao90_dehyphen_buffer(
    const uint8_t *in, size_t in_len,
    uint8_t *out, size_t out_cap,
    uint32_t out_stats[3]
) {
    if (out_stats) out_stats[0] = out_stats[1] = out_stats[2] = 0u;
    if (!in || !out || out_cap < in_len) return 0u; /* fail-closed capacity guard (Z3 P5 proves out_len <= in_len) */

    size_t i = 0u, o = 0u;
    size_t word_start_out = 0u;
    int in_word = 0;

    while (i < in_len) {
        uint8_t c = in[i];
        /* Fast inline path for ASCII letters (95%+ of Portuguese corpus bytes) */
        if (c < 0x80u) {
            if ((uint32_t)((c | 0x20u) - (uint8_t)'a') < 26u) {
                if (!in_word) { word_start_out = o; in_word = 1; }
                out[o++] = c;
                ++i;
                continue;
            }
            if (c == (uint8_t)'-' && in_word && (i + 1u) < in_len &&
                (in[i + 1u] == (uint8_t)'\n' || (in[i + 1u] == (uint8_t)'\r' && (i + 2u) < in_len && in[i + 2u] == (uint8_t)'\n'))) {
                size_t next = (in[i + 1u] == (uint8_t)'\r') ? (i + 3u) : (i + 2u);
                while (next < in_len && (in[next] == (uint8_t)' ' || in[next] == (uint8_t)'\t')) ++next;
                uint8_t r0_base = 0u;
                size_t r0_step = 1u;
                if (next < in_len && decode_pt_letter(in + next, in_len - next, &r0_base, &r0_step)) {
                    size_t llen = o - word_start_out;
                    dh_action_t act = decide_from_r0(out + word_start_out, llen, r0_base);
                    if (out_stats) out_stats[(unsigned)act] += 1u;
                    if (act == DH_ACTION_KEEP_HYPHEN) {
                        out[o++] = (uint8_t)'-';
                        in_word = 0; /* reset word boundary so chained compounds ("ex-\nvice-\npresidente") isolate next stem */
                    } else if (act == DH_ACTION_DOUBLE_RS) {
                        /* Preserve uppercase/lowercase typography ("AUTO-\nRETRATO" -> "AUTORRETRATO") */
                        uint8_t prev = out[o - 1u];
                        uint8_t dbl = (prev >= 'A' && prev <= 'Z' && in[next] >= 'A' && in[next] <= 'Z')
                                      ? (uint8_t)(r0_base - 32u)
                                      : r0_base;
                        out[o++] = dbl;
                    }
                    i = next;
                    continue;
                }
            }
            in_word = 0;
            out[o++] = c;
            ++i;
            continue;
        }
        uint8_t base_ch = 0u;
        size_t step = 1u;
        if (decode_pt_letter(in + i, in_len - i, &base_ch, &step)) {
            if (!in_word) { word_start_out = o; in_word = 1; }
            out[o++] = in[i];
            if (step == 2u) out[o++] = in[i + 1u];
            i += step;
        } else {
            in_word = 0;
            out[o++] = in[i++];
        }
    }
    return o;
}
