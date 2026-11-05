#!/usr/bin/env python3
"""Generates lcm_globals.c for the large_code_model test (PowerPC only):
LCM_GLOBAL_COUNT distinct global variables, past the 64 KB / 16384-slot
TOC limit of the small code model, and lcm_sum()/lcm_expected() to check
that each one still resolves to the correct address under -mcmodel=large.
"""
import sys

# 16384 slots (4 bytes each) is the small-model TOC limit; comfortably past it.
COUNT = 20000

def main():
    out_path = sys.argv[1]
    lines = [f"int lcm_g{i} = {i};" for i in range(COUNT)]
    lines.append("long lcm_sum(void) {")
    lines.append("  long s = 0;")
    lines.extend(f"  s += lcm_g{i};" for i in range(COUNT))
    lines.append("  return s;")
    lines.append("}")
    lines.append(f"long lcm_expected(void) {{ return {COUNT * (COUNT - 1) // 2}L; }}")
    with open(out_path, "w") as f:
        f.write("\n".join(lines) + "\n")

if __name__ == "__main__":
    main()
