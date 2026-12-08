cmake_minimum_required(VERSION 3.18)
project(pty_bridge LANGUAGES CXX)

add_library(pty_bridge SHARED pty_bridge.cpp)
target_compile_features(pty_bridge PRIVATE cxx_std_20)
target_link_options(pty_bridge PRIVATE "-Wl,-z,max-page-size=16384")
target_link_libraries(pty_bridge PRIVATE log)
