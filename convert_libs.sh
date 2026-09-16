#!/bin/bash -e

MSTOOLS_DIR=/usr/src/mstools
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

for arch_dir in "${MSTOOLS_DIR}"/lib/*/; do
    arch="$(basename "${arch_dir}")"
    mkdir -p "${MSTOOLS_DIR}/newlib/${arch}"
    for l in "${arch_dir}"*.lib; do
        name="$(basename "${l}")"
        echo "${arch}/${name}"
        workdir="$(mktemp -d)"
        count="$(python3 "${SCRIPT_DIR}/ar_split.py" "${l}" "${workdir}")"
        echo "  members: ${count}"
        llvm-ar rc "${MSTOOLS_DIR}/newlib/${arch}/${name}" "${workdir}"/*.obj
        echo "  newlib: ${MSTOOLS_DIR}/newlib/${arch}/${name}"
        rm -rf "${workdir}"
    done
done
