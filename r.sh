#!/usr/bin/env bash
set -euo pipefail

PRESET="${1:-tsan}"
ARG="${2:-}"

export CXX="${CXX:-g++-13}"

run_cmd() {
    if [[ "${PRESET}" == "tsan" && "$(uname -s)" == "Linux" ]]; then
        setarch "$(uname -m)" -R "$@"
    else
        "$@"
    fi
}

# Mode 1: Direct single .cpp file (e.g., ./run.sh release modules/03_mutex_and_deadlocks/listing_3_1.cpp)
if [[ -n "${ARG}" && "${ARG}" == *.cpp ]]; then
    if [[ ! -f "${ARG}" ]]; then
        echo "Error: file '${ARG}' not found" >&2
        exit 1
    fi

    OUT_DIR="build/single/${PRESET}"
    mkdir -p "${OUT_DIR}"
    BIN="${OUT_DIR}/$(basename "${ARG}" .cpp)"

    COMMON_FLAGS=(-std=c++20 -Wall -Wextra -pthread -save-temps=obj -fverbose-asm)

    case "${PRESET}" in
        tsan)    FLAGS=("${COMMON_FLAGS[@]}" -g -O1 -fsanitize=thread) ;;
        asan)    FLAGS=("${COMMON_FLAGS[@]}" -g -O1 -fsanitize=address,undefined) ;;
        release) FLAGS=("${COMMON_FLAGS[@]}" -O3) ;;
        *)       echo "Error: unknown preset '${PRESET}' (use tsan, asan, or release)" >&2; exit 1 ;;
    esac

    "${CXX}" "${FLAGS[@]}" -Iinclude "${ARG}" -o "${BIN}"
    run_cmd "${BIN}"
    exit 0
fi

# Mode 2 & 3: Full CMake workflow (single target or entire CTest suite)
if [[ ! -d "build/${PRESET}" ]]; then
    cmake --preset "${PRESET}"
fi

if [[ -n "${ARG}" ]]; then
    cmake --build --preset "${PRESET}" --target "${ARG}"
    BIN="$(find "build/${PRESET}" -not -path '*/CMakeFiles/*' -type f -executable -name "${ARG}" | head -n 1)"
    if [[ -z "${BIN}" ]]; then
        echo "Error: CMake target '${ARG}' not found in build/${PRESET}" >&2
        exit 1
    fi
    run_cmd "${BIN}"
else
    cmake --build --preset "${PRESET}"
    run_cmd ctest --preset "${PRESET}" --timeout 30 --output-on-failure
fi
