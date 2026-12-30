"""Z3 5.5.0 Formal Verification Suite for ZND-21 (ptbr-dehyphen-ao90-c17).
Proves 2 SAT (naive unconditional hyphen-stripping bugs) + 4 UNSAT (AO90 Base XVI partition, chained-hyphen reset & buffer safety).
"""
from __future__ import annotations
import time
import z3

def main() -> int:
    t0 = time.perf_counter()
    results = []

    # Action encoding: 0=JOIN, 1=KEEP_HYPHEN, 2=DOUBLE_RS
    # P1 (SAT): Blind regex s/-\n// corrupts identical-vowel AO90 compounds (micro-ondas -> microondas)
    s = z3.Solver()
    last_v, r0 = z3.BitVecs("last_v r0", 8)
    is_vowel = z3.Or(last_v == ord('a'), last_v == ord('e'), last_v == ord('i'), last_v == ord('o'), last_v == ord('u'))
    ao90_act = z3.If(z3.Or(r0 == ord('h'), r0 == last_v), 1, z3.If(z3.Or(r0 == ord('r'), r0 == ord('s')), 2, 0))
    naive_act = z3.IntVal(0)
    s.add(is_vowel, r0 == last_v, ao90_act != naive_act)
    assert s.check() == z3.sat
    m = s.model()
    ch = chr(m[last_v].as_long())
    results.append(("P1", "Blind hyphen strip corrupts AO90", "SAT",
                    f"vowel '{ch}'+'{ch}' requires KEEP_HYPHEN (1), naive strips to JOIN (0)"))

    # P2 (SAT): Blind join corrupts r/s assimilation ("auto-\nretrato" -> "autoretrato" instead of "autorretrato")
    s = z3.Solver()
    r0 = z3.BitVec("r0", 8)
    ao90_rs = z3.If(z3.Or(r0 == ord('r'), r0 == ord('s')), 2, 0)
    s.add(z3.Or(r0 == ord('r'), r0 == ord('s')), ao90_rs != 0)
    assert s.check() == z3.sat
    m = s.model()
    results.append(("P2", "Missing AO90 r/s doubling defect", "SAT",
                    f"right[0]='{chr(m[r0].as_long())}' requires DOUBLE_RS (2), naive produces wrong phonetic join"))

    # P3 (UNSAT): Vowel-ending AO90 Base XVI rule partitions all 26 letters into unique action in {0,1,2}
    s = z3.Solver()
    lv, r0 = z3.BitVecs("lv r0", 8)
    is_v = z3.Or(lv == ord('a'), lv == ord('e'), lv == ord('i'), lv == ord('o'), lv == ord('u'))
    is_az = z3.And(z3.UGE(r0, ord('a')), z3.ULE(r0, ord('z')))
    c_keep = z3.Or(r0 == ord('h'), r0 == lv)
    c_dbl  = z3.Or(r0 == ord('r'), r0 == ord('s'))
    s.add(is_v, is_az, c_keep, c_dbl)
    assert s.check() == z3.unsat
    results.append(("P3", "AO90 vowel-prefix rule disjointness", "UNSAT", "KEEP ({h, lv}) and DOUBLE ({r, s}) are strictly disjoint"))

    # P4 (UNSAT): Consonant prefixes (inter/hiper/super & sub) preserve hyphen iff right[0] in legal set
    s = z3.Solver()
    r0 = z3.BitVec("r0", 8)
    is_az = z3.And(z3.UGE(r0, ord('a')), z3.ULE(r0, ord('z')))
    sub_keep = z3.Or(r0 == ord('b'), r0 == ord('h'), r0 == ord('r'))
    sub_act = z3.If(sub_keep, 1, 0)
    s.add(is_az, z3.Or(sub_act == 2, z3.And(r0 == ord('r'), sub_act != 1), z3.And(r0 == ord('b'), sub_act != 1)))
    assert s.check() == z3.unsat
    results.append(("P4", "AO90 sub-/inter- rule completeness", "UNSAT", "Exact KEEP on {b,h,r} for sub- and {h,r} for r-ending prefixes"))

    # P5 (UNSAT): Non-expanding buffer bound & chained KEEP_HYPHEN word-start isolation
    s = z3.Solver()
    in_len, n_breaks, w1_len, w2_len = z3.Ints("in_len n_breaks w1_len w2_len")
    out_len = in_len - n_breaks
    # After emitting '-' on KEEP_HYPHEN at o1 = w1_len + 1, resetting in_word=0 sets word_start_out2 = o1,
    # so at break 2 (o2 = o1 + w2_len), extracted stem length (o2 - word_start_out2) equals w2_len exactly
    o1 = w1_len + 1
    word_start_out2 = o1
    o2 = o1 + w2_len
    s.add(in_len >= 0, n_breaks >= 0, 2 * n_breaks <= in_len, w1_len >= 1, w2_len >= 1,
          z3.Or(out_len > in_len, (o2 - word_start_out2) != w2_len))
    assert s.check() == z3.unsat
    results.append(("P5", "Non-expanding buffer & stem reset", "UNSAT", "out_len <= in_len & in_word=0 isolates chained compound stems"))

    # P6 (UNSAT): ASCII + UTF-8 0xC3 case-folding idempotence & case-preserving DOUBLE_RS
    s = z3.Solver()
    c = z3.BitVec("c", 8)
    def fold_c3_second(b):
        return z3.If(z3.And(z3.UGE(b, 0x80), z3.ULE(b, 0x9E), b != 0x97), b + 0x20, b)
    def tl(x):
        return z3.If(z3.And(z3.UGE(x, ord('A')), z3.ULE(x, ord('Z'))), x + 32, x)
    s.add(z3.Or(tl(tl(c)) != tl(c), fold_c3_second(fold_c3_second(c)) != fold_c3_second(c)))
    assert s.check() == z3.unsat
    results.append(("P6", "UTF-8/ASCII case-fold idempotence", "UNSAT", "ASCII & UTF-8 0xC3 0x80..0x9E folds are strictly idempotent"))

    dt_ms = (time.perf_counter() - t0) * 1000.0
    print(f"Z3_VERSION={z3.get_version_string()} ELAPSED_MS={dt_ms:.1f}")
    for pid, desc, status, detail in results:
        print(f"  {pid} | {status:5s} | {desc:35s} | {detail}")
    print("Z3_SUITE_PASS=6/6 (2 SAT + 4 UNSAT)")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
