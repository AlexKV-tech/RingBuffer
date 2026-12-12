cmake_minimum_required(VERSION 3.20)
project(ring_buffer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(ring_buf ring_buf.cpp)
target_compile_options(ring_buf PRIVATE -Wall -Wextra -Wpedantic -Werror)

find_package(Threads REQUIRED)
target_link_libraries(ring_buf PRIVATE Threads::Threads)
