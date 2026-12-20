cmake_minimum_required(VERSION 3.18)
project(zorex LANGUAGES CXX)

add_library(zorex SHARED
    ue4_api.cpp
    hooks.cpp
    cheat_core.cpp
    jni_glue.cpp
)
target_link_libraries(zorex log dl)
