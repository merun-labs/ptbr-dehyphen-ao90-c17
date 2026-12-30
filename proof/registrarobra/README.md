# Cryptographic Prior-Art Proofs — `ZND-21` (`ptbr-dehyphen-ao90-c17` · `v1.0.0`)

This directory archives definitive, independently verifiable prior-art certificates and OpenTimestamps (`.ots`) proofs anchored on the **Bitcoin Mainnet** via [RegistrarObra](https://registrarobra.com.br/verificar) (zero-upload local SHA-256 hashing; no private cadastral form is published here).

## Bitcoin Mainnet Anchor (Confirmed)

- **Bitcoin Block:** `#982298`
- **Block Hash:** `000000000000000000022df1d557ce00facacb2fe01afdfadacd0afff6e90100`
- **Block Timestamp:** `2026-12-30 11:33:57 UTC` (`30/12/2026 08:33:57 BRT`)
- **Bitcoin Transaction:** [`86451d580b653651f32e107a09c2c4e582c5c27047c7fba2513d1b61bbdc996a`](https://mempool.space/tx/86451d580b653651f32e107a09c2c4e582c5c27047c7fba2513d1b61bbdc996a)
- **Merkle Batch ID:** `fd9222f9-3a8d-418f-abfb-85c0a6b4e61a`
- **Declared Author / Entity:** `R. Morbeck` — `Merun Labs Ltda` (`ORCID 0009-0009-8291-4263`)

## Anchored Artifacts (`v1.0.0`)

| Artifact | Reference | Registration ID | SHA-256 (Original File) | Certificates | OTS Proof |
| :--- | :---: | :--- | :--- | :---: | :--- |
| `paper/ZND-21_PTBR_PostOCR_Dehyphenation_AO90_C17_EN.pdf` | `REG-2026-1230-63047F0A` | `63047f0a-15f6-4ea5-870c-2d9c9878ffb2` | `4913d6bd3a7e6fbbc2fae92f1d49331e90b17e67c94cb727fa81cd5979decde5` | `paper-en/` (`8` langs) | `ots/prova-blockchain-arquivo-63047F0A.ots` |
| `paper/ZND-21_Deshifenizacao_Normalizacao_PosOCR_AO90_C17_PT-BR.pdf` | `REG-2026-1230-FFA21395` | `ffa21395-82f7-4ed9-a082-53ac3b503c0d` | `b453b4bc9584223db0735f4fab7ca309be29f9ee02b323f4f1867a30179a9b30` | `paper-pt-br/` (`8` langs) | `ots/prova-blockchain-arquivo-FFA21395.ots` |
| `ptbr-dehyphen-ao90-c17_v1.0.0_2026-12-29_SOURCE_SNAPSHOT.txt` (canonical deterministic `v1.0.0` source manifest) | `REG-2026-1230-FCF77992` | `fcf77992-2c5d-4daa-8f52-c0081a501619` | `c901ea11997892d7e81f44a890e54fb346272b85bd7d45b09a2e49fe536679e4` | `source-v1.0.0/` (`en`) | `ots/prova-blockchain-arquivo-FCF77992.ots` |

## Independent Verification (Zero Dependence on RegistrarObra)

Because future releases on `main` may revise the PDFs while these `.ots` proofs are permanently bound to the exact `v1.0.0` bytes, always extract the tagged `v1.0.0` PDF via `git show` before verifying with `ots`:

```bash
# Verify EN preprint (v1.0.0) against Bitcoin block #982298
git show v1.0.0:paper/ZND-21_PTBR_PostOCR_Dehyphenation_AO90_C17_EN.pdf > /tmp/ZND-21_EN_v1.0.0.pdf
sha256sum /tmp/ZND-21_EN_v1.0.0.pdf
# Expected: 4913d6bd3a7e6fbbc2fae92f1d49331e90b17e67c94cb727fa81cd5979decde5
ots verify -f /tmp/ZND-21_EN_v1.0.0.pdf proof/registrarobra/ots/prova-blockchain-arquivo-63047F0A.ots

# Verify PT-BR preprint (v1.0.0) against Bitcoin block #982298
git show v1.0.0:paper/ZND-21_Deshifenizacao_Normalizacao_PosOCR_AO90_C17_PT-BR.pdf > /tmp/ZND-21_PT-BR_v1.0.0.pdf
sha256sum /tmp/ZND-21_PT-BR_v1.0.0.pdf
# Expected: b453b4bc9584223db0735f4fab7ca309be29f9ee02b323f4f1867a30179a9b30
ots verify -f /tmp/ZND-21_PT-BR_v1.0.0.pdf proof/registrarobra/ots/prova-blockchain-arquivo-FFA21395.ots
```

Alternatively, verify any SHA-256 directly on any public Bitcoin explorer (`mempool.space` / `blockstream.info`) or at `https://registrarobra.com.br/verificar`.
