cmake_minimum_required(VERSION 3.15)
project(‌bulletzombie‌ VERSION 1.1.0 LANGUAGES CXX C)

if(MSVC)
    add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:/utf-8>)
else()
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(LLAMA_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(LLAMA_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(LLAMA_INSTALL OFF CACHE BOOL "" FORCE)
set(GGML_INSTALL OFF CACHE BOOL "" FORCE)

add_subdirectory(libs/llama.cpp)

add_library(‌bulletzombie‌ STATIC
    src/‌bulletzombie‌.cpp
    libs/sqlite3/sqlite3.c
    libs/sqlite_vec/sqlite-vec.c
)

target_include_directories(‌bulletzombie‌ PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_include_directories(‌bulletzombie‌ PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/sqlite3
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/sqlite_vec
)

target_compile_definitions(‌bulletzombie‌ PRIVATE
    SQLITE_CORE
    SQLITE_THREADSAFE=1
    SQLITE_ENABLE_FTS5
    SQLITE_ENABLE_JSON1
)

target_link_libraries(‌bulletzombie‌ PRIVATE
    llama
    ggml-cuda
    ggml-cpu
    ggml
    ggml-base
)

install(TARGETS ‌bulletzombie‌
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES include/‌bulletzombie‌.h DESTINATION include)

if (WIN32)
    set(LLAMA_LIB_NAME "llama.lib")
    set(GGML_LIB_NAME "ggml.lib")
    set(GGML_CPU_LIB_NAME "ggml-cpu.lib")
    set(GGML_BASE_LIB_NAME "ggml-base.lib")
    if (GGML_CUDA)
        set(GGML_GPU_LIB_NAME "ggml-cuda.lib")
    endif()
else()
    set(LLAMA_LIB_NAME "libllama.a")
    set(GGML_LIB_NAME "libggml.a")
    set(GGML_CPU_LIB_NAME "libggml-cpu.a")
    set(GGML_BASE_LIB_NAME "libggml-base.a")
    # VULKAN GPU
    if (GGML_VULKAN)
        set(GGML_GPU_LIB_NAME "libggml-vulkan.a")
    endif()
endif()

file(GLOB_RECURSE LLAMA_LIB_PATH "${CMAKE_BINARY_DIR}/${LLAMA_LIB_NAME}")
file(GLOB_RECURSE GGML_LIB_PATH "${CMAKE_BINARY_DIR}/${GGML_LIB_NAME}")
file(GLOB_RECURSE GGML_CPU_LIB_PATH "${CMAKE_BINARY_DIR}/${GGML_CPU_LIB_NAME}")
file(GLOB_RECURSE GGML_BASE_LIB_PATH "${CMAKE_BINARY_DIR}/${GGML_BASE_LIB_NAME}")

foreach(LIB_PATH ${LLAMA_LIB_PATH} ${GGML_LIB_PATH} ${GGML_CPU_LIB_PATH} ${GGML_BASE_LIB_PATH})
    install(FILES ${LIB_PATH} DESTINATION lib)
endforeach()