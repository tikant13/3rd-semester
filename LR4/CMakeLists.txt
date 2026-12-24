cmake_minimum_required(VERSION 3.16)
project(LR4_multithreading CXX)

set(CMAKE_CXX_STANDARD 20)          # нужен для std::barrier и std::counting_semaphore
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)     # замеры времени имеют смысл только с оптимизацией
endif()

find_package(Threads REQUIRED)

add_executable(task1 task1/main.cpp)
add_executable(task2 task2/main.cpp)
add_executable(task3 task3/main.cpp)
target_link_libraries(task1 Threads::Threads)
target_link_libraries(task2 Threads::Threads)
target_link_libraries(task3 Threads::Threads)

# Google Benchmark собирается, только если библиотека установлена
find_package(benchmark QUIET)
if(benchmark_FOUND)
  add_executable(bench_task1 bench/bench_task1.cpp)
  target_link_libraries(bench_task1 benchmark::benchmark Threads::Threads)
else()
  message(STATUS "Google Benchmark не найден: bench_task1 пропущен")
endif()
