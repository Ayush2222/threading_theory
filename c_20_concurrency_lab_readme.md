# C++20 Concurrency Lab

![CI](https://github.com/Ayush2222/threading_theory/actions/workflows/ci.yml/badge.svg)

A structured, sanitizer-verified C++20 concurrency engineering repository covering thread lifecycles, cooperative cancellation, synchronization primitives, concurrent data structures, and thread pools.

Built with **CMake Presets**, **Ninja**, **GCC 13 (`g++-13`)**, **ThreadSanitizer (TSan)**, **AddressSanitizer + UBSan (ASan)**, and **GitHub Actions CI**.

---

## Repository Structure

```text
cpp20-concurrency-lab/
├── CMakeLists.txt                # Global C++20, warning, and pthread target configuration
├── CMakePresets.json             # Reproducible build profiles (tsan, asan, release)
├── run.sh                        # Unified runner for single .cpp files, CMake targets, and CTest
├── .github/workflows/ci.yml      # Matrix CI running release, tsan, and asan (fail-fast: false)
├── cmake/                        # Shared CMake helper modules
├── include/concurrency_lab/      # Reusable project-wide concurrency headers
├── modules/                      # Topic-isolated concurrency modules and book listings
│   ├── CMakeLists.txt
│   ├── 01_thread_lifecycle/
│   ├── 02_cooperative_cancellation/
│   ├── 03_mutex_and_deadlocks/
│   ├── 04_interruptible_queue/
│   ├── 05_cpp20_sync_primitives/
│   └── 06_cancellable_thread_pool/
├── tests/                        # Cross-module regression tests (CTest)
│   ├── CMakeLists.txt
│   └── test_concurrency.cpp
└── docs/
    └── learning-log.md           # Sanitizer traces, race post-mortems, and study notes
```

---

## Curriculum & Module Status

| Module | Topic | Focus Areas | Status |
| :--- | :--- | :--- | :--- |
| `01_thread_lifecycle` | Thread Lifecycle | `std::thread`, `std::jthread`, RAII ownership, joining invariants | Active |
| `02_cooperative_cancellation` | Cooperative Cancellation | `std::stop_source`, `std::stop_token`, `std::stop_callback` | Planned |
| `03_mutex_and_deadlocks` | Mutexes & Deadlocks | Data races, `std::mutex`, `std::scoped_lock`, `std::shared_mutex`, lock ordering | Active |
| `04_interruptible_queue` | Interruptible Queue | `std::condition_variable_any`, bounded/unbounded producer-consumer queues | Planned |
| `05_cpp20_sync_primitives` | C++20 Sync Primitives | `std::latch`, `std::barrier`, `std::counting_semaphore` | Planned |
| `06_cancellable_thread_pool` | Cancellable Thread Pool | Work dispatch, graceful shutdown, exception propagation | Planned |

---

## Prerequisites

* **OS:** Linux (`x86_64` or `aarch64` / ARM64)
* **Compiler:** `g++-13` (C++20 support)
* **Build Tools:** `cmake >= 3.23` (for CMake Presets) and `ninja-build`

```bash
sudo apt update && sudo apt install -y g++-13 cmake ninja-build
```

---

## Quick Start (`./run.sh`)

`run.sh` abstracts compiler selection (`CXX=g++-13`), CMake preset configuration, and Linux ARM64 ASLR handling (`setarch "$(uname -m)" -R` for TSan) into a single command.

### 1. Run the Full Test Suite (Matches CI)

```bash
./run.sh tsan       # Build all CMake targets & run CTest under ThreadSanitizer
./run.sh asan       # Build all CMake targets & run CTest under AddressSanitizer + UBSan
./run.sh release    # Build all CMake targets & run CTest with -O3 (no sanitizers)
```

### 2. Build & Run a Single CMake Module Target

```bash
./run.sh tsan 03_mutex_and_deadlocks
./run.sh asan 03_mutex_and_deadlocks
./run.sh release 03_mutex_and_deadlocks
```

### 3. Run a Standalone `.cpp` Experiment or Book Listing (No `CMakeLists.txt` Edit Needed)

```bash
./run.sh tsan modules/03_mutex_and_deadlocks/listing_3_1.cpp
./run.sh asan modules/03_mutex_and_deadlocks/listing_3_1.cpp
./run.sh release modules/03_mutex_and_deadlocks/listing_3_1.cpp
```

Standalone binaries compile into `build/single/<preset>/` (gitignored) with `-Iinclude` enabled. Because they are not registered with `add_test()`, intentional data-race or deadlock experiments can be committed alongside study notes without breaking CI on `main`.

---

## Build Presets & Sanitizers

| Preset | Purpose | Output Directory |
| :--- | :--- | :--- |
| `tsan` | Detects data races, lock-order inversions, and threading bugs (`-fsanitize=thread`) | `build/tsan/` |
| `asan` | Detects out-of-bounds memory access, use-after-free, leaks, and UB (`-fsanitize=address,undefined`) | `build/asan/` |
| `release` | Optimized production build without sanitizer overhead (`-O3`) | `build/release/` |

> **ARM64 Linux Note:** GCC 13's ThreadSanitizer runtime can abort on startup under wide ASLR address layouts (`FATAL: ThreadSanitizer: unexpected memory mapping`). `run.sh` automatically wraps TSan executions in `setarch "$(uname -m)" -R` on Linux so no manual prefix is required.

---

## Daily Development Workflow

1. **Experiment:** Add or edit `.cpp` files inside the active module folder under `modules/` and run them immediately with `./run.sh tsan <file.cpp>` and `./run.sh asan <file.cpp>`.
2. **Consolidate:** Move the finalized, race-free chapter implementation into the module's `main.cpp` (and reusable headers into `include/concurrency_lab/`), and document key TSan/ASan findings in `docs/learning-log.md`.
3. **Verify globally:**

```bash
./run.sh tsan && ./run.sh asan && ./run.sh release
```

4. **Commit & push:**

```bash
git pull
git status
git add .
git commit -m "study(03-mutex): update module 3 and learning log"
git push
```

---

## Adding a New Module

1. Create `CMakeLists.txt` and `main.cpp` inside the target folder under `modules/` (e.g., `modules/04_interruptible_queue/`).
2. Register the directory in `modules/CMakeLists.txt`:

```cmake
add_subdirectory(04_interruptible_queue)
```

3. Run `./run.sh tsan` to build and verify the new module automatically.

---

## CI/CD

GitHub Actions (`.github/workflows/ci.yml`) runs automatically on pushes and pull requests to `main` across a 3-preset matrix (`release`, `tsan`, `asan`) with `fail-fast: false`, ensuring every sanitizer report is captured independently on each run.

---

## Cleaning Build Artifacts

All compiled outputs, object files, and CMake caches live inside `build/` (ignored by Git) and can be safely removed at any time:

```bash
rm -rf build
```