cmake_minimum_required(VERSION 3.16)
project(sys_monitor_sender)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
    main.cpp
)

add_executable(sys_monitor_sender ${SOURCES})

target_link_libraries(sys_monitor_sender pthread)