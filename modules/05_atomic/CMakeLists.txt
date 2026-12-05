add_executable(05_atomic main.cpp)
target_link_libraries(05_atomic PRIVATE concurrency_lab)
add_test(NAME module_05_atomic COMMAND 05_atomic)
