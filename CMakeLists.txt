cmake_minimum_required(VERSION 3.20)
project(cpp20_concurrency_lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_TSAN "Enable ThreadSanitizer" OFF)
option(ENABLE_ASAN "Enable Address+Undefined Sanitizer" OFF)

find_package(Threads REQUIRED)

add_library(concurrency_warnings INTERFACE)
if(MSVC)
    target_compile_options(concurrency_warnings INTERFACE /W4 /permissive- /FAs)
else()
    target_compile_options(concurrency_warnings INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow
        -save-temps=obj -fverbose-asm
    )
endif()

if(ENABLE_TSAN)
    message(STATUS "ThreadSanitizer Enabled")
    add_compile_options(-fsanitize=thread -g -fno-omit-frame-pointer)
    add_link_options(-fsanitize=thread)
elseif(ENABLE_ASAN)
    message(STATUS "AddressSanitizer + UBSan Enabled")
    add_compile_options(-fsanitize=address,undefined -g -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

add_library(concurrency_lab INTERFACE)
target_include_directories(concurrency_lab INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(concurrency_lab INTERFACE Threads::Threads concurrency_warnings)

if(UNIX AND NOT APPLE)
    target_link_libraries(concurrency_lab INTERFACE atomic)
endif()

enable_testing()
add_subdirectory(modules)
add_subdirectory(tests)
