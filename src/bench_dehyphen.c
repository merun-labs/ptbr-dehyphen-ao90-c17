/* ABBA Paired Benchmark + L2 UTF-8 AO90 Base XVI & Fuzz Audit Harness for ZND-21 (ISO C17) */
#define _POSIX_C_SOURCE 200809L
#define _CRT_SECURE_NO_WARNINGS
#include "dehyphen_ao90.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static uint64_t now_ns(void) {
    static LARGE_INTEGER freq;
    LARGE_INTEGER c;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&c);
    return (uint64_t)((c.QuadPart * 1000000000ULL) / (uint64_t)freq.QuadPart);
}
static void pin_core2(void) { SetThreadAffinityMask(GetCurrentThread(), (DWORD_PTR)(1ULL << 2)); }
#else
#include <time.h>
static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}
static void pin_core2(void) {}
#endif

static uint64_t fnv64_bytes(const uint8_t *p, size_t n) {
    uint64_t h = 14695981039346656037ULL;
    for (size_t i = 0; i < n; ++i) { h ^= (uint64_t)p[i]; h *= 1099511628211ULL; }
    return h;
}

static int ref_decode_pt(const uint8_t *s, size_t rem, uint8_t *base, size_t *step) {
    uint8_t c = s[0];
    if (c < 0x80u) {
        *step = 1u;
        uint8_t lo = (c >= 'A' && c <= 'Z') ? (uint8_t)(c + 32u) : c;
        if (lo >= 'a' && lo <= 'z') { *base = lo; return 1; }
        return 0;
    }
    if (c == 0xC3u && rem >= 2u && ((s[1] & 0xC0u) == 0x80u)) {
        uint8_t b = (uint8_t)(s[1] | 0x20u);
        if (b >= 0xA0u && b <= 0xA3u) { *base = 'a'; *step = 2u; return 1; }
        if (b == 0xA7u)               { *base = 'c'; *step = 2u; return 1; }
        if (b >= 0xA8u && b <= 0xAAu) { *base = 'e'; *step = 2u; return 1; }
        if (b == 0xADu)               { *base = 'i'; *step = 2u; return 1; }
        if (b >= 0xB3u && b <= 0xB5u) { *base = 'o'; *step = 2u; return 1; }
        if (b == 0xBAu || b == 0xBCu) { *base = 'u'; *step = 2u; return 1; }
    }
    *step = 1u;
    return 0;
}

/* Baseline naive heap-copying linear scan dehyphenator (41 UTF-8 AO90 stems) */
static size_t naive_dehyphen(const uint8_t *in, size_t in_len, uint8_t *out, size_t out_cap) {
    static const char *KEEP[] = {"al\xC3\xA9m","aqu\xC3\xA9m","beija","ex","guarda","porta",
                                 "pr\xC3\xA9","pr\xC3\xB3","p\xC3\xB3s","rec\xC3\xA9m","sem","vice"};
    static const char *VOW[]  = {"aero","agro","ante","anti","arqui","auto","contra","eletro","extra",
                                 "infra","intra","macro","mega","micro","mini","multi","neo","proto",
                                 "pseudo","retro","semi","sobre","supra","tele","ultra"};
    static const char *REND[] = {"hiper","inter","super"};
    if (out_cap < in_len) return 0u;
    size_t i = 0u, o = 0u, wstart = 0u;
    int in_w = 0;
    while (i < in_len) {
        if (in[i] == '-' && in_w && i + 1u < in_len && in[i + 1u] == '\n') {
            size_t nx = i + 2u;
            while (nx < in_len && (in[nx] == ' ' || in[nx] == '\t')) ++nx;
            uint8_t r0 = 0u; size_t rst = 1u;
            if (nx < in_len && ref_decode_pt(in + nx, in_len - nx, &r0, &rst)) {
                size_t llen = o - wstart;
                char *lw = (char *)malloc(llen + 1u);
                for (size_t k = 0u; k < llen; ++k) {
                    uint8_t b = out[wstart + k];
                    if (b >= 'A' && b <= 'Z') b = (uint8_t)(b + 32u);
                    else if (k > 0u && out[wstart + k - 1u] == 0xC3u && b >= 0x80u && b <= 0x9Eu && b != 0x97u) b = (uint8_t)(b + 0x20u);
                    lw[k] = (char)b;
                }
                lw[llen] = '\0';
                int act = 0;
                for (size_t k = 0u; k < sizeof(KEEP)/sizeof(KEEP[0]); ++k) if (strcmp(lw, KEEP[k]) == 0) act = 1;
                for (size_t k = 0u; k < sizeof(VOW)/sizeof(VOW[0]); ++k) if (strcmp(lw, VOW[k]) == 0) {
                    if (r0 == 'h' || r0 == (uint8_t)lw[llen - 1u]) act = 1;
                    else if (r0 == 'r' || r0 == 's') act = 2;
                }
                for (size_t k = 0u; k < sizeof(REND)/sizeof(REND[0]); ++k) if (strcmp(lw, REND[k]) == 0) {
                    if (r0 == 'h' || r0 == 'r') act = 1;
                }
                if (strcmp(lw, "sub") == 0 && (r0 == 'b' || r0 == 'h' || r0 == 'r')) act = 1;
                free(lw);
                if (act == 1) { out[o++] = '-'; in_w = 0; }
                else if (act == 2) {
                    uint8_t prev = out[o - 1u];
                    out[o++] = (prev >= 'A' && prev <= 'Z' && in[nx] >= 'A' && in[nx] <= 'Z') ? (uint8_t)(r0 - 32u) : r0;
                }
                i = nx;
                continue;
            }
        }
        uint8_t bch = 0u; size_t stp = 1u;
        if (ref_decode_pt(in + i, in_len - i, &bch, &stp)) {
            if (!in_w) { wstart = o; in_w = 1; }
            for (size_t k = 0u; k < stp; ++k) out[o++] = in[i + k];
            i += stp;
        } else {
            in_w = 0;
            out[o++] = in[i++];
        }
    }
    return o;
}

static int run_ao90_suite(void) {
    struct { const char *in; const char *exp; } cases[] = {
        {"admi-\nnistra\xC3\xA7\xC3\xA3o", "administra\xC3\xA7\xC3\xA3o"},
        {"micro-\nondas", "micro-ondas"},
        {"auto-\n\xC3\xB4nibus", "auto-\xC3\xB4nibus"},
        {"anti-\ninflamat\xC3\xB3rio", "anti-inflamat\xC3\xB3rio"},
        {"anti-\nhigi\xC3\xAAnico", "anti-higi\xC3\xAAnico"},
        {"auto-\nretrato", "autorretrato"},
        {"anti-\nsocial", "antissocial"},
        {"AUTO-\nRETRATO", "AUTORRETRATO"},                           /* ALL-CAPS Diário Oficial header */
        {"ANTI-\nSOCIAL", "ANTISSOCIAL"},                             /* ALL-CAPS s-assimilation */
        {"auto-\nestrada", "autoestrada"},
        {"extra-\noficial", "extraoficial"},
        {"inter-\nregional", "inter-regional"},
        {"inter-\nnacional", "internacional"},
        {"sub-\nregi\xC3\xA3o", "sub-regi\xC3\xA3o"},
        {"sub-\nbase", "sub-base"},
        {"sub-\ndiretor", "subdiretor"},
        {"pr\xC3\xA9-\nescola", "pr\xC3\xA9-escola"},
        {"pre-\ndeterminar", "predeterminar"},
        {"p\xC3\xB3s-\ngradua\xC3\xA7\xC3\xA3o", "p\xC3\xB3s-gradua\xC3\xA7\xC3\xA3o"},
        {"pro-\nmover", "promover"},
        {"rec\xC3\xA9m-\nnascido", "rec\xC3\xA9m-nascido"},
        {"vice-\npresidente", "vice-presidente"},
        {"ex-\nvice-\npresidente", "ex-vice-presidente"},             /* chained double line-break compound */
        {"p\xC3\xB3s-\nauto-\nretrato", "p\xC3\xB3s-autorretrato"}    /* chained KEEP_HYPHEN + DOUBLE_RS */
    };
    int pass = 0, tot = (int)(sizeof(cases)/sizeof(cases[0]));
    uint8_t buf[128];
    uint32_t st[3];
    for (int i = 0; i < tot; ++i) {
        size_t ilen = strlen(cases[i].in);
        size_t n = ao90_dehyphen_buffer((const uint8_t *)cases[i].in, ilen, buf, sizeof(buf) - 1u, st);
        buf[n] = '\0';
        if (strcmp((const char *)buf, cases[i].exp) == 0) ++pass;
        else fprintf(stderr, "AO90_FAIL [%d] -> '%s' (exp '%s')\n", i, (const char *)buf, cases[i].exp);
    }
    int cap_ok = (ao90_dehyphen_buffer((const uint8_t *)"micro-\nondas", 12u, buf, 8u, st) == 0u);

    /* L2 10,000-case random UTF-8 / truncated 0xC3 / chained-hyphen canary fuzz audit */
    uint64_t rng = 0xA090F021ULL;
    uint8_t f_in[80], f_guard[112];
    int fuzz_ok = 0;
    for (int f = 0; f < 10000; ++f) {
        rng ^= rng >> 12; rng ^= rng << 25; rng ^= rng >> 27;
        size_t flen = (size_t)((rng * 0x2545F4914F6CDD1DULL) % 64ULL);
        for (size_t j = 0; j < flen; ++j) {
            rng ^= rng >> 12; rng ^= rng << 25; rng ^= rng >> 27;
            uint8_t b = (uint8_t)(rng & 0xFFu);
            if ((j % 6u) == 2u) b = (uint8_t)'-';
            else if ((j % 6u) == 3u) b = (uint8_t)'\n';
            else if ((j % 9u) == 0u) b = 0xC3u;
            f_in[j] = b;
        }
        memset(f_guard, 0xA5, sizeof(f_guard));
        size_t wrote = ao90_dehyphen_buffer(f_in, flen, f_guard + 16, flen, st);
        int ok = (wrote <= flen);
        for (size_t k = 0; k < 16; ++k) if (f_guard[k] != 0xA5u) ok = 0;
        for (size_t k = 16 + flen; k < sizeof(f_guard); ++k) if (f_guard[k] != 0xA5u) ok = 0;
        if (ok) ++fuzz_ok;
    }
    printf("AO90_SUITE=%d/%d CAP_GUARD=%d FUZZ_L2=%d/10000\n", pass, tot, cap_ok, fuzz_ok);
    return (pass == tot) && cap_ok && (fuzz_ok == 10000);
}

int main(void) {
    pin_core2();
    if (!run_ao90_suite()) return 1;

    static const char *SNIPPETS[] = {
        "O decreto admi-\nnistrativo trata de infra-\nestrutura e micro-\nondas no setor p\xC3\xBA" "blico. ",
        "O ex-\nvice-\npresidente revisou a norma extra-\noficial e o plano ANTI-\nSOCIAL em sess\xC3\xA3o. ",
        "A regra inter-\nregional e o parecer da sub-\nregi\xC3\xA3o permitem pro-\nmover ensino pr\xC3\xA9-\nescolar. ",
        "O ato consti-\ntucional evita erro anti-\nhigi\xC3\xAAnico em auto-\n\xC3\xB4nibus e AUTO-\nRETRATO oficial. "
    };
    const size_t N = 1500;
    size_t cap = N * 128u + 64u;
    uint8_t *src = (uint8_t *)malloc(cap);
    size_t slen = 0;
    for (size_t i = 0; i < N; ++i) {
        const char *s = SNIPPETS[i & 3u];
        size_t l = strlen(s);
        memcpy(src + slen, s, l);
        slen += l;
    }
    uint8_t *o1 = (uint8_t *)malloc(slen + 4096u);
    uint8_t *o2 = (uint8_t *)malloc(slen + 4096u);
    uint32_t stats[3];
    size_t n1 = ao90_dehyphen_buffer(src, slen, o1, slen + 4096u, stats);
    size_t n2 = naive_dehyphen(src, slen, o2, slen + 4096u);
    if (n1 == 0u || n1 != n2 || memcmp(o1, o2, n1) != 0) {
        fprintf(stderr, "PARITY_FAIL n1=%zu n2=%zu\n", n1, n2);
        return 2;
    }
    uint64_t h = fnv64_bytes(o1, n1);
    printf("PARITY_OK in_bytes=%zu out_bytes=%zu joins=%u keeps=%u doubles=%u fnv64=0x%016llx\n",
           slen, n1, stats[0], stats[1], stats[2], (unsigned long long)h);

    const int REPS = 60, R = 15;
    volatile uint64_t sink = 0;
    for (int w = 0; w < 3; ++w) {
        size_t nw1 = naive_dehyphen(src, slen, o2, slen + 4096u);
        size_t nw2 = ao90_dehyphen_buffer(src, slen, o1, slen + 4096u, stats);
        sink ^= (uint64_t)(o2[nw1 - 1u] ^ o1[nw2 - 1u]);
    }
    for (int r = 0; r < R; ++r) {
        uint64_t t0, t1, a1, b1, b2, a2;
        t0 = now_ns(); for (int k = 0; k < REPS; ++k) { size_t n = naive_dehyphen(src, slen, o2, slen + 4096u); sink ^= o2[n-1]; } t1 = now_ns(); a1 = t1 - t0;
        t0 = now_ns(); for (int k = 0; k < REPS; ++k) { size_t n = ao90_dehyphen_buffer(src, slen, o1, slen + 4096u, stats); sink ^= o1[n-1]; } t1 = now_ns(); b1 = t1 - t0;
        t0 = now_ns(); for (int k = 0; k < REPS; ++k) { size_t n = ao90_dehyphen_buffer(src, slen, o1, slen + 4096u, stats); sink ^= o1[n-1]; } t1 = now_ns(); b2 = t1 - t0;
        t0 = now_ns(); for (int k = 0; k < REPS; ++k) { size_t n = naive_dehyphen(src, slen, o2, slen + 4096u); sink ^= o2[n-1]; } t1 = now_ns(); a2 = t1 - t0;
        double kib = (double)slen / 1024.0;
        double base_ns = (double)(a1 + a2) / (2.0 * (double)REPS * kib);
        double cand_ns = (double)(b1 + b2) / (2.0 * (double)REPS * kib);
        printf("ABBA r=%02d base_ns=%.2f cand_ns=%.2f ratio=%.4f\n", r + 1, base_ns, cand_ns, base_ns / cand_ns);
    }
    printf("SINK=0x%016llx\n", (unsigned long long)sink);
    free(src); free(o1); free(o2);
    return 0;
}
