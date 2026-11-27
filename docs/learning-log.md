## 2026-11-27 — Module 3: Unsynchronized Data Race Observed

- **Context:** Running `03_mutex_and_deadlocks` in `modules/03_mutex_and_deadlocks/main.cpp` under ThreadSanitizer (`tsan` preset with `setarch "$(uname -m)" -R`).
- **Observed Warning:**

```text
WARNING: ThreadSanitizer: data race (pid=3950)
  Read of size 4 at 0xaaaaaaac0010 by thread T2:
    #0 g() /home/ayush/threading2/cpp20-concurrency-lab/modules/03_mutex_and_deadlocks/main.cpp:11 (03_mutex_and_deadlocks+0x1140) (BuildId: 1585b32f48add42e5bf3143d33befc440e3ff28a)
    #1 void std::__invoke_impl<void, void (*)()>(std::__invoke_other, void (*&&)()) /usr/include/c++/13/bits/invoke.h:61 (03_mutex_and_deadlocks+0x11a8) (BuildId: 1585b32f48add42e5bf3143d33befc440e3ff28a)
    #2 std::__invoke_result<void (*)()>::type std::__invoke<void (*)()>(void (*&&)()) /usr/include/c++/13/bits/invoke.h:96 (03_mutex_and_deadlocks+0x11a8)
    #3 void std::thread::_Invoker<std::tuple<void (*)()> >::_M_invoke<0ul>(std::_Index_tuple<0ul>) /usr/include/c++/13/bits/std_thread.h:292 (03_mutex_and_deadlocks+0x11a8)
    #4 std::thread::_Invoker<std::tuple<void (*)()> >::operator()() /usr/include/c++/13/bits/std_thread.h:299 (03_mutex_and_deadlocks+0x11a8)
    #5 std::thread::_State_impl<std::thread::_Invoker<std::tuple<void (*)()> > >::_M_run() /usr/include/c++/13/bits/std_thread.h:244 (03_mutex_and_deadlocks+0x11a8)
    #6 <null> <null> (libstdc++.so.6+0xe1adc) (BuildId: 7c239d1743727054caa3df1ab866bfa72cd4dd93)

  Previous write of size 4 at 0xaaaaaaac0010 by thread T1:
    #0 f() /home/ayush/threading2/cpp20-concurrency-lab/modules/03_mutex_and_deadlocks/main.cpp:8 (03_mutex_and_deadlocks+0x1100) (BuildId: 1585b32f48add42e5bf3143d33befc440e3ff28a)
    #1 void std::__invoke_impl<void, void (*)()>(std::__invoke_other, void (*&&)()) /usr/include/c++/13/bits/invoke.h:61 (03_mutex_and_deadlocks+0x11a8) (BuildId: 1585b32f48add42e5bf3143d33befc440e3ff28a)
    #2 std::__invoke_result<void (*)()>::type std::__invoke<void (*)()>(void (*&&)()) /usr/include/c++/13/bits/invoke.h:96 (03_mutex_and_deadlocks+0x11a8)
    #3 void std::thread::_Invoker<std::tuple<void (*)()> >::_M_invoke<0ul>(std::_Index_tuple<0ul>) /usr/include/c++/13/bits/std_thread.h:292 (03_mutex_and_deadlocks+0x11a8)
    #4 std::thread::_Invoker<std::tuple<void (*)()> >::operator()() /usr/include/c++/13/bits/std_thread.h:299 (03_mutex_and_deadlocks+0x11a8)
    #5 std::thread::_State_impl<std::thread::_Invoker<std::tuple<void (*)()> > >::_M_run() /usr/include/c++/13/bits/std_thread.h:244 (03_mutex_and_deadlocks+0x11a8)
    #6 <null> <null> (libstdc++.so.6+0xe1adc) (BuildId: 7c239d1743727054caa3df1ab866bfa72cd4dd93)

  Location is global 'a' of size 4 at 0xaaaaaaac0010 (03_mutex_and_deadlocks+0x20010)

  Thread T2 (tid=3953, running) created by main thread at:
    #0 pthread_create ../../../../src/libsanitizer/tsan/tsan_interceptors_posix.cpp:1022 (libtsan.so.2+0x5dd98) (BuildId: dc0d657f42587fea53114ce058dbdfe5834e0205)
    #1 std::thread::_M_start_thread(std::unique_ptr<std::thread::_State, std::default_delete<std::thread::_State> >, void (*)()) <null> (libstdc++.so.6+0xe1c64) (BuildId: 7c239d1743727054caa3df1ab866bfa72cd4dd93)
    #2 main /home/ayush/threading2/cpp20-concurrency-lab/modules/03_mutex_and_deadlocks/main.cpp:15 (03_mutex_and_deadlocks+0xed4) (BuildId: 1585b32f48add42e5bf3143d33befc440e3ff28a)

  Thread T1 (tid=3952, finished) created by main thread at:
    #0 pthread_create ../../../../src/libsanitizer/tsan/tsan_interceptors_posix.cpp:1022 (libtsan.so.2+0x5dd98) (BuildId: dc0d657f42587fea53114ce058dbdfe5834e0205)
    #1 std::thread::_M_start_thread(std::unique_ptr<std::thread::_State, std::default_delete<std::thread::_State> >, void (*)()) <null> (libstdc++.so.6+0xe1c64) (BuildId: 7c239d1743727054caa3df1ab866bfa72cd4dd93)
    #2 main /home/ayush/threading2/cpp20-concurrency-lab/modules/03_mutex_and_deadlocks/main.cpp:14 (03_mutex_and_deadlocks+0xec0) (BuildId: 1585b32f48add42e5bf3143d33befc440e3ff28a)

SUMMARY: ThreadSanitizer: data race /home/ayush/threading2/cpp20-concurrency-lab/modules/03_mutex_and_deadlocks/main.cpp:11 in g()
```

- **What Happened:** Thread `T1` wrote 4 bytes to global variable `a` (`main.cpp:8`) while thread `T2` read 4 bytes from `a` (`main.cpp:11`) without synchronization, resulting in an unsynchronized data race.
