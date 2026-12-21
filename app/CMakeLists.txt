cmake_minimum_required(VERSION 3.18)
project(zQ9x LANGUAGES CXX)

add_library(zQ9x SHARED
    ue4_api.cpp
    hooks.cpp
    cheat_core.cpp
    jni_glue.cpp
)
target_link_libraries(zQ9x log dl)
