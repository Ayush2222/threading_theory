#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 ]]; then
    echo "Usage:"
    echo "  ./bench.sh <file.cpp|cmake_target> [second_file.cpp|second_target]"
    echo "  RUNS=50 WARMUPS=5 ./bench.sh ./modules/05_atomic/memory_order_seq_cst.cpp"
    exit 1
fi

CXX="${CXX:-g++-13}"
WARMUPS="${WARMUPS:-5}"
RUNS="${RUNS:-30}"

build_release() {
    local arg="$1"
    if [[ "$arg" == *.cpp ]]; then
        [[ -f "$arg" ]] || { echo "Error: file '$arg' not found" >&2; exit 1; }
        local out_dir="build/single/release"
        mkdir -p "$out_dir"
        local bin="${out_dir}/$(basename "$arg" .cpp)"
        "$CXX" -std=c++20 -O3 -Wall -Wextra -pthread -Iinclude "$arg" -o "$bin"
        echo "$bin"
    else
        [[ -d "build/release" ]] || cmake --preset release >/dev/null
        cmake --build --preset release --target "$arg" >&2
        local bin
        bin="$(find build/release -not -path '*/CMakeFiles/*' -type f -executable -name "$arg" | head -n 1)"
        [[ -n "$bin" ]] || { echo "Error: target '$arg' not found in build/release" >&2; exit 1; }
        echo "$bin"
    fi
}

BINS=()
for arg in "$@"; do
    BINS+=("$(build_release "$arg")")
done

echo "=== Hyperfine (warmups=${WARMUPS}, runs=${RUNS}) ==="
hyperfine --warmup "$WARMUPS" --runs "$RUNS" --export-json bench_results.json "${BINS[@]}"

for bin in "${BINS[@]}"; do
    echo -e "\n=== perf stat (${bin}) ==="
    perf stat -r 10 "$bin"
done
