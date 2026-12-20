cmake_minimum_required(VERSION 3.18)
project(zorex LANGUAGES CXX)

# Ищем исходники в стандартной папке, а если не там — подхватываем из корня проекта
set(ZOREX_SOURCES
    ue4_api.cpp
    hooks.cpp
    cheat_core.cpp
    jni_glue.cpp
)

# Если файлы лежат в src/main/cpp — используем их
set(CPP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src/main/cpp)
if(NOT EXISTS ${CPP_DIR}/ue4_api.cpp)
    message(WARNING "ue4_api.cpp not found in ${CPP_DIR}, using root dir")
    set(CPP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)
endif()

add_library(zorex SHARED
    ${CPP_DIR}/ue4_api.cpp
    ${CPP_DIR}/hooks.cpp
    ${CPP_DIR}/cheat_core.cpp
    ${CPP_DIR}/jni_glue.cpp
)

target_include_directories(zorex PRIVATE ${CPP_DIR})
target_link_libraries(zorex log dl)
