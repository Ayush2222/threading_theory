# C++20 Concurrency Lab

Hands-on concurrency engineering using C++20, GCC 13, CMake Presets, and Thread/Address Sanitizers.

## Module Progress

| Module | Focus Area | Status | Verification |
|---|---|---|---|
| **01** | Thread Lifecycle & `std::jthread` | Active / Starter | TSan & ASan Green |
| **02** | Cooperative Cancellation & `std::stop_token` | Planned | Pending |
| **03** | Mutexes, Deadlocks & `std::shared_mutex` | In Progress | In Verification |
| **04** | Interruptible Queues & `std::condition_variable` | Planned | Pending |
| **05** | C++20 Sync Primitives (`std::latch`, `barrier`, `atomic_ref`) | Planned | Pending |
| **06** | Cancellable Thread Pool Engine | Planned | Pending |

## Quick Start (Build & Test)

```bash
# Configure and build ThreadSanitizer target
cmake --preset tsan
cmake --build --preset tsan

# Run test suite with TSan ASLR workaround
setarch "$(uname -m)" -R ctest --preset tsan --output-on-failure
```
