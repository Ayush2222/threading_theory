#!/usr/bin/env bash
set -euo pipefail

export DEBIAN_FRONTEND=noninteractive

echo "==> [1/6] Updating APT package index..."
sudo apt-get update -y

echo "==> [2/6] Installing core build tools (CMake, Ninja, GCC toolchain, binutils, setarch)..."
sudo apt-get install -y \
    build-essential \
    cmake \
    ninja-build \
    git \
    curl \
    ca-certificates \
    binutils \
    util-linux

echo "==> [3/6] Installing GCC 13 (g++-13 + TSan/ASan/UBSan runtimes)..."
if apt-cache show g++-13 >/dev/null 2>&1; then
    sudo apt-get install -y gcc-13 g++-13
else
    echo "    g++-13 not in default APT repos; adding ppa:ubuntu-toolchain-r/test..."
    sudo apt-get install -y software-properties-common
    sudo add-apt-repository -y ppa:ubuntu-toolchain-r/test
    sudo apt-get update -y
    sudo apt-get install -y gcc-13 g++-13
fi

echo "==> [4/6] Installing LLVM/Clang analysis tools + libc++ (clang, llvm-mca, llvm-objdump, libc++)..."
sudo apt-get install -y \
    clang \
    llvm \
    libc++-dev \
    libc++abi-dev

echo "==> [5/6] Installing hyperfine (CLI benchmarking)..."
if apt-cache show hyperfine >/dev/null 2>&1; then
    sudo apt-get install -y hyperfine
else
    echo "    hyperfine not in default APT repos; downloading latest .deb from GitHub..."
    ARCH="$(dpkg --print-architecture)"
    DEB_URL="$(curl -fsSL https://api.github.com/repos/sharkdp/hyperfine/releases/latest \
        | grep -oE "https://[^\"]*/hyperfine_[0-9.]+_${ARCH}\.deb" \
        | head -n 1 || true)"
    if [[ -n "${DEB_URL}" ]]; then
        TMP_DEB="$(mktemp --suffix=.deb)"
        curl -fsSL "${DEB_URL}" -o "${TMP_DEB}"
        sudo apt-get install -y "${TMP_DEB}"
        rm -f "${TMP_DEB}"
    else
        echo "Warning: Could not find a hyperfine .deb for architecture '${ARCH}'; skipping."
    fi
fi

echo "==> [6/6] Installing Linux perf tools (AWS EC2 kernel aware)..."
KERNEL_REL="$(uname -r)"
if ! sudo apt-get install -y linux-tools-common linux-tools-aws "linux-tools-${KERNEL_REL}" 2>/dev/null; then
    sudo apt-get install -y linux-tools-common linux-tools-generic "linux-tools-${KERNEL_REL}" 2>/dev/null || \
        echo "Warning: Matching linux-tools package for kernel '${KERNEL_REL}' unavailable; skipping perf."
fi

echo ""
echo "==> Verifying installed toolchain..."
check_tool() {
    local name="$1"
    local cmd="$2"
    if command -v "$name" >/dev/null 2>&1; then
        printf "  [OK]   %-12s -> %s\n" "$name" "$(eval "$cmd" 2>&1 | head -n 1)"
    else
        printf "  [MISS] %-12s\n" "$name"
    fi
}

check_tool "cmake"     "cmake --version"
check_tool "ctest"     "ctest --version"
check_tool "ninja"     "ninja --version"
check_tool "g++-13"    "g++-13 --version"
check_tool "clang++"   "clang++ --version"
check_tool "llvm-mca"  "llvm-mca --version"
check_tool "c++filt"   "c++filt --version"
check_tool "setarch"   "setarch --version"
check_tool "hyperfine" "hyperfine --version"
check_tool "perf"      "perf --version"

if printf '#include <iostream>\nint main(){}\n' | clang++ -x c++ -std=c++20 -stdlib=libc++ - -o /tmp/libcxx_check 2>/dev/null; then
    printf "  [OK]   %-12s -> clang++ -stdlib=libc++ works\n" "libc++"
    rm -f /tmp/libcxx_check
else
    printf "  [MISS] %-12s\n" "libc++"
fi

echo ""
echo "==> Setup complete!"
echo "Next steps in your repo:"
echo "  rm -rf build build-*"
echo "  ./run.sh tsan 06_lock_based_concurrent_data_structures"
echo ""
echo "Note: To compile with Clang's libc++:"
echo "  clang++ -std=c++20 -O3 -stdlib=libc++ -pthread your_file.cpp"
echo ""
echo "Note: If 'perf' reports permission errors on EC2, run:"
echo "  sudo sysctl -w kernel.perf_event_paranoid=-1 kernel.kptr_restrict=0"
