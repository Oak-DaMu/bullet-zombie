cmake_minimum_required(VERSION 3.21)
project(llama_ai VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(LLAMA_BUILD_EXAMPLES OFF) 
set(LLAMA_BUILD_TESTS OFF)    

set(GGML_CUDA ON CACHE BOOL "" FORCE)

add_subdirectory(llama.cpp)

# find_package(Boost REQUIRED COMPONENTS system thread)
if(POLICY CMP0167)
    cmake_policy(SET CMP0167 OLD)
endif()
find_package(Boost REQUIRED COMPONENTS system thread CONFIG NO_MODULE)

find_package(SQLite3 REQUIRED)

add_executable(llama_ai llama_ai.cpp)

target_include_directories(llama_ai PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/llama.cpp)

target_link_libraries(llama_ai PRIVATE llama)

target_link_libraries(llama_ai PRIVATE Boost::system Boost::thread)

target_link_libraries(llama_ai PRIVATE SQLite3::SQLite3)

if(WIN32)
    add_custom_command(TARGET llama_ai POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:llama_ai>
            $<TARGET_FILE_DIR:llama_ai>
        COMMAND_EXPAND_LISTS
        COMMENT "Copying runtime DLLs to executable directory..."
    )
endif()

if(MSVC)
    add_compile_options(/utf-8)
endif()

install(TARGETS llama_ai RUNTIME DESTINATION bin)

include(InstallRequiredSystemLibraries)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/Release/sqlite3.dll
    DESTINATION bin
    OPTIONAL
)

set(CPACK_PACKAGE_NAME "llama_ai")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_VENDOR "Test")

set(CPACK_GENERATOR "ZIP") 

include(CPack)