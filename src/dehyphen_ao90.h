/* ptbr-dehyphen-ao90-c17 — Zero-FP, Zero-Malloc PT-BR Post-OCR Dehyphenation & AO90 Rules (ZND-21)
 * License: MIT | Author: R. Morbeck (Merun Labs, 2026) | 100% open/public AO90 orthography rules
 */
#ifndef PTBR_DEHYPHEN_AO90_H
#define PTBR_DEHYPHEN_AO90_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DH_ACTION_JOIN        = 0, /* Remove hyphen + newline: "admi-\nnistracao" -> "administracao" */
    DH_ACTION_KEEP_HYPHEN = 1, /* Preserve legitimate compound hyphen: "micro-\nondas" -> "micro-ondas" */
    DH_ACTION_DOUBLE_RS   = 2  /* AO90 vowel + r/s assimilation: "auto-\nretrato" -> "autorretrato" */
} dh_action_t;

/* Pure Zero-FP, Division-Free, Zero-Malloc TU (src/dehyphen_ao90_tu.c) */
int         ao90_is_open_prefix(const uint8_t *word, size_t len, uint8_t *out_last_vowel);
dh_action_t ao90_decide_linebreak(const uint8_t *left, size_t llen, const uint8_t *right, size_t rlen);
size_t      ao90_dehyphen_buffer(
    const uint8_t *in, size_t in_len,
    uint8_t *out, size_t out_cap,
    uint32_t out_stats[3]
);

#ifdef __cplusplus
}
#endif
#endif
