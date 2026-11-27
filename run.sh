#!/usr/bin/env bash
set -euo pipefail

PRESET="${1:-tsan}"
TARGET="${2:-}"

export CXX="${CXX:-g++-13}"

# Configure once if this preset's build folder does not exist yet
if [[ ! -d "build/${PRESET}" ]]; then
    cmake --preset "${PRESET}"
fi

# Automatically disable ASLR only for TSan on Linux
run_cmd() {
    if [[ "${PRESET}" == "tsan" && "$(uname -s)" == "Linux" ]]; then
        setarch "$(uname -m)" -R "$@"
    else
        "$@"
    fi
}

if [[ -n "${TARGET}" ]]; then
    cmake --build --preset "${PRESET}" --target "${TARGET}"
    BIN="$(find "build/${PRESET}" -not -path '*/CMakeFiles/*' -type f -executable -name "${TARGET}" | head -n 1)"
    if [[ -z "${BIN}" ]]; then
        echo "Error: executable '${TARGET}' not found in build/${PRESET}" >&2
        exit 1
    fi
    run_cmd "${BIN}"
else
    cmake --build --preset "${PRESET}"
    run_cmd ctest --preset "${PRESET}" --timeout 30 --output-on-failure
fi
