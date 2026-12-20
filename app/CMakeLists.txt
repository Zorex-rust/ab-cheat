cmake_minimum_required(VERSION 3.18)
project(zorex LANGUAGES CXX)

add_library(dobby SHARED IMPORTED)
set_target_properties(dobby PROPERTIES IMPORTED_LOCATION
    ${CMAKE_SOURCE_DIR}/libs/arm64-v8a/libdobby.so)

add_library(zorex SHARED
    ue4_api.cpp
    hooks.cpp
    cheat_core.cpp
    jni_glue.cpp
)
target_include_directories(zorex PRIVATE ${CMAKE_SOURCE_DIR}/libs/include)
target_link_libraries(zorex dobby log dl)
