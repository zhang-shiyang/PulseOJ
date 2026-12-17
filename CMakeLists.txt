cmake_minimum_required(VERSION 3.14)
project(PulseOJ LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra)

find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(JSONCPP REQUIRED jsoncpp)

# --- PulseRPC dependency (prefer local sibling ../PulseRPC, fallback to FetchContent v1.0.0) ---
set(PULSERPC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../PulseRPC" CACHE PATH "Path to local PulseRPC directory")
set(PULSERPC_GIT_REPO "https://github.com/zhang-shiyang/PulseRPC.git" CACHE STRING "PulseRPC Git repository URL")
set(PULSERPC_GIT_TAG "v1.0.0" CACHE STRING "PulseRPC Git tag/branch for FetchContent")

set(RPC_BUILD_EXAMPLES ON CACHE BOOL "" FORCE)
set(RPC_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(RPC_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(RPC_BUILD_APPS ON CACHE BOOL "" FORCE)

if(EXISTS "${PULSERPC_DIR}/CMakeLists.txt")
    message(STATUS "PulseRPC: using local directory ${PULSERPC_DIR}")
    add_subdirectory("${PULSERPC_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/pulserpc_build")
    set(PULSERPC_SOURCE_DIR "${PULSERPC_DIR}")
else()
    include(FetchContent)
    message(STATUS "PulseRPC: fetching ${PULSERPC_GIT_REPO} (${PULSERPC_GIT_TAG}) via FetchContent...")
    FetchContent_Declare(
        PulseRPC
        GIT_REPOSITORY ${PULSERPC_GIT_REPO}
        GIT_TAG ${PULSERPC_GIT_TAG}
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(PulseRPC)
    set(PULSERPC_SOURCE_DIR "${pulserpc_SOURCE_DIR}")
endif()

# 1. Distributed Judge Worker (PulseRPC RpcServer on PulseNet)
add_executable(compile_worker compile_server/compile_server.cc)
target_link_libraries(compile_worker PRIVATE rpc_core)

# 2. OJ Web Portal (Model + View + PulseRPC Client + PulseConfig Hot-Reload)
add_executable(oj_server oj_server/oj_server.cc)
target_link_libraries(oj_server PRIVATE rpc_core)

# 3. End-to-End Distributed Judge Test
option(OJ_BUILD_TESTS "Build PulseOJ end-to-end tests" ON)
if(OJ_BUILD_TESTS)
    add_executable(oj_e2e_test tests/oj_e2e_test.cpp)
    target_include_directories(oj_e2e_test PRIVATE
        ${PULSERPC_SOURCE_DIR}/apps/config_center
    )
    target_link_libraries(oj_e2e_test PRIVATE rpc_core)
endif()
