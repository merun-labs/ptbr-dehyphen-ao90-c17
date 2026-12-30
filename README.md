# `ptbr-dehyphen-ao90-c17` (`ZND-21` · `v1.0.1`)

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.25802199.svg)](https://doi.org/10.5281/zenodo.25802199)
[![ORCID](https://img.shields.io/badge/ORCID-0009--0009--8291--4263-A6CE39.svg)](https://orcid.org/0009-0009-8291-4263)
[![Bitcoin Prior Art](https://img.shields.io/badge/Bitcoin%20Block-%23982298-F7931A.svg)](proof/registrarobra/README.md)
**Deterministic UTF-8 Post-OCR Dehyphenation and AO90 Normalization in Brazilian Portuguese via Zero-Malloc ISO C17 and Z3**

- **Author:** R. Morbeck (Merun Labs, Brasília, DF, Brazil · ORCID: `0009-0009-8291-4263`)
- **Preprint (EN + PT-BR, CC BY 4.0):** [`paper/ZND-21_PTBR_PostOCR_Dehyphenation_AO90_C17_EN.pdf`](paper/ZND-21_PTBR_PostOCR_Dehyphenation_AO90_C17_EN.pdf) and [`paper/ZND-21_Deshifenizacao_Normalizacao_PosOCR_AO90_C17_PT-BR.pdf`](paper/ZND-21_Deshifenizacao_Normalizacao_PosOCR_AO90_C17_PT-BR.pdf)
- **Permanent Archival DOI (Zenodo / CERN):** [`10.5281/zenodo.25802199`](https://doi.org/10.5281/zenodo.25802199) (Concept DOI — resolves to latest version)
- **Code License:** MIT (`LICENSE`)

## Summary of Verified Results (`2026-12-29`)

| Check | Windows 11 (`MSVC 19.50 /O2`) | Linux WSL2 (`GCC 13.3.0 -O2`) |
|---|---|---|
| Isolated TU `.text` | `1878 B` (`7` C funcs) | `2375 B` (`3` ELF syms) |
| 6-Class ISA Gate v1.2 (`FP/FMA/DIV/CHK/ABI/EVEX`) | `0 / 0 / 0 / 0 / 0 / 0` (`PASS`) | `0 / 0 / 0 / 0 / 0 / 0` (`PASS`) |
| Cross-OS Parity Hash (`FNV-64`) | `0x1c0b6f6b8b14f0be` | `0x1c0b6f6b8b14f0be` |
| ABBA Median `p50` (`max` tail, `r=15`, Core 2) | `9521.69 -> 2175.00 ns/KiB` (`max=2284.63`, `4.38x`, `rIQR=1.91%`) | `9429.87 -> 1988.65 ns/KiB` (`max=3375.49`, `4.69x`, `rIQR=3.60%`) |
| Exact $2^{15}$ Wilcoxon / Cliff's $\delta$ | `p = 6.10e-05`, `\|delta\| = 1.00` | `p = 6.10e-05`, `\|delta\| = 1.00` |
| Formal Proofs (`Z3 5.5.0`) | `6/6 PASS (2 SAT + 4 UNSAT)` | `6/6 PASS (2 SAT + 4 UNSAT)` |

## Quick Reproduction (`< 30 s`)

Prerequisite: ISO C17 compiler (`gcc` or `cl.exe`) and Python 3 with `z3-solver` (`python3 -m pip install z3-solver`).

```bash
# Linux / WSL2
make test

# Windows (x64 Native Tools Command Prompt for VS)
build_msvc.bat
```

## AI-Accelerated Research Disclosure

This open-access technical preprint and its companion MIT artifact were developed by the human author with AI-assisted drafting and code-review tooling. All formal Z3 proofs, 6-class assembly audits, and dual-compiler benchmarks were executed directly on local hardware and independently audited by the author, who assumes sole scientific responsibility.

## Prior-Art & Blockchain Provenance

Cryptographic prior-art certificates (EN + PT-BR preprints in 8 languages, deterministic `v1.0.0` source snapshot in EN, and independent OpenTimestamps `.ots` proofs anchored on Bitcoin Mainnet via RegistrarObra) are archived in [`proof/registrarobra/`](proof/registrarobra/README.md).
