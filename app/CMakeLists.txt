cmake_minimum_required(VERSION 3.18)
project(zQ9x LANGUAGES CXX)

set(CPP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src/main/cpp)

add_library(zQ9x SHARED
    ${CPP_DIR}/ue4_api.cpp
    ${CPP_DIR}/hooks.cpp
    ${CPP_DIR}/cheat_core.cpp
    ${CPP_DIR}/jni_glue.cpp
)

target_include_directories(zQ9x PRIVATE ${CPP_DIR})
target_link_libraries(zQ9x log dl) 
