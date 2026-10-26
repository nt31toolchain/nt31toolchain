#!/usr/bin/env python3
"""Checks that each table function whose fallback does work (it uses its
parameters or calls a function) has a test in the hand-written test file.
Usage: check_coverage.py <api directory> <test source>...

A function counts as tested if a test source has the text "nt31_<name>(".
The functions with a constant fallback have generated tests.
"""
import glob
import importlib.util
import os
import sys


def main():
    api, sources = sys.argv[1], sys.argv[2:]
    here = os.path.dirname(os.path.abspath(__file__))
    specification = importlib.util.spec_from_file_location("gen_shims", os.path.join(here, "..", "gen_shims.py"))
    gen_shims = importlib.util.module_from_spec(specification)
    specification.loader.exec_module(gen_shims)
    text = "".join(open(source).read() for source in sources)
    missing = []
    for table in sorted(glob.glob(os.path.join(api, "*.txt"))):
        for _, _, _, name, parameters, fallback in gen_shims.read_table(table):
            if gen_shims.fallback_is_constant(fallback, gen_shims.parameter_names(parameters)):
                continue
            if "nt31_%s(" % name not in text:
                missing.append("%s: %s" % (os.path.basename(table), name))
    if missing:
        print("No test for the fallback of %d functions:" % len(missing))
        print("\n".join("  " + entry for entry in missing))
        sys.exit(1)
    print("Each fallback that does work has a test.")


if __name__ == "__main__":
    main()
