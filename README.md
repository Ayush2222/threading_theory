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
│   ├── All the modules...
├── tests/                        # Cross-module regression tests (CTest) // in development
│   ├── CMakeLists.txt
│   └── test_concurrency.cpp
```

---

## Curriculum & Module Status

| Module | Topic | Focus Areas | Status |
| :--- | :--- | :--- | :--- |
| `01_thread_lifecycle` | Thread Lifecycle | `std::thread`, `std::jthread`, RAII ownership, joining invariants | Completed |
| `02_cooperative_cancellation` | Cooperative Cancellation | `std::stop_source`, `std::stop_token`, `std::stop_callback` | Completed |
| `03_mutex_and_deadlocks` | Mutexes & Deadlocks | Data races, `std::mutex`, `std::scoped_lock`, `std::shared_mutex`, lock ordering | Completed |
| `04_synchronizing_concurrent_operations` | Synchronizing Concurrent Operations | `std::condition_variable`, `std::future`, `std::promise`, `std::packaged_task`, `std::async`, `std::latch`, `std::barrier` | Completed |
| `05_atomic` | C++ Memory Model & Atomics | `std::atomic`, `std::atomic_flag`, memory orderings (`relaxed`, `acquire`/`release`, `acq_rel`, `seq_cst`), CAS, fences | Completed |
| `06_lock_based_concurrent_data_structures` | Lock-Based Concurrent Data Structures | Thread-safe stack & queue, fine-grained locking, dummy nodes, concurrent lookup table & list | Completed |
| `07_lock_free_concurrent_data_structures` | Lock-Free Concurrent Data Structures | Lock-free stack, SPSC & general lock-free queues, CAS loops, memory reclamation, ABA problem | Completed |
| `08_concurrent_code` | Designing Concurrent Code | Parallel algorithms (`for_each`, `find`, `partial_sum`, quicksort), false sharing, cache-line alignment, exception safety | Completed |
| `09_threadpools` | Thread Pools & Thread Management | Fixed & work-stealing thread pools, waitable tasks (`std::future`), local work queues, interruptible threads | Completed |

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
