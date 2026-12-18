cmake_minimum_required(VERSION 3.20)
project(netJeep LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default to Release for single-config generators (Ninja, Makefiles).
get_property(_is_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if (NOT _is_multi_config AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif ()

option(NETJEEP_BUILD_TESTS "Build unit tests" ON)
# OFF: use system packages first (vcpkg / Homebrew / apt) and download only if missing.
# ON:  always download and build dependencies from source.
option(NETJEEP_FETCH_DEPS "Always download dependencies instead of using system packages" OFF)

include(FetchContent)
if (POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif ()

find_package(Threads REQUIRED)

# ---------------------------------------------------------------------------
# nlohmann_json (header-only)
# ---------------------------------------------------------------------------
if (NOT NETJEEP_FETCH_DEPS)
    find_package(nlohmann_json 3.10 CONFIG QUIET)
endif ()
if (NOT TARGET nlohmann_json::nlohmann_json)
    message(STATUS "nlohmann_json: downloading")
    FetchContent_Declare(
            nlohmann_json
            URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif ()

# ---------------------------------------------------------------------------
# Standalone Asio (header-only)
# ---------------------------------------------------------------------------
if (NOT NETJEEP_FETCH_DEPS)
    find_path(ASIO_INCLUDE_DIR asio.hpp)
endif ()
if (NOT ASIO_INCLUDE_DIR)
    message(STATUS "asio: downloading")
    FetchContent_Declare(
            asio
            URL https://github.com/chriskohlhoff/asio/archive/refs/tags/asio-1-30-2.tar.gz
    )
    FetchContent_MakeAvailable(asio)
    set(ASIO_INCLUDE_DIR ${asio_SOURCE_DIR}/asio/include)
endif ()
message(STATUS "asio include: ${ASIO_INCLUDE_DIR}")

add_library(netjeep_asio INTERFACE)
target_include_directories(netjeep_asio SYSTEM INTERFACE ${ASIO_INCLUDE_DIR})
target_compile_definitions(netjeep_asio INTERFACE ASIO_STANDALONE ASIO_NO_DEPRECATED)
target_link_libraries(netjeep_asio INTERFACE Threads::Threads)
if (WIN32)
    # Target Windows, Asio needs Winsock.
    target_compile_definitions(netjeep_asio INTERFACE _WIN32_WINNT=0x0A00 WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(netjeep_asio INTERFACE ws2_32 mswsock)
endif ()

# ---------------------------------------------------------------------------
# Crypto++
#   1. CMake config package (vcpkg: cryptopp::cryptopp)
#   2. pkg-config (Homebrew: libcryptopp, Debian/Ubuntu: libcrypto++)
#   3. build from source via cryptopp-cmake
# ---------------------------------------------------------------------------
add_library(netjeep_cryptopp INTERFACE)
set(_cryptopp_found OFF)

if (NOT NETJEEP_FETCH_DEPS)
    find_package(cryptopp CONFIG QUIET)
    if (TARGET cryptopp::cryptopp)
        target_link_libraries(netjeep_cryptopp INTERFACE cryptopp::cryptopp)
        set(_cryptopp_found ON)
        message(STATUS "cryptopp: CMake package")
    else ()
        find_package(PkgConfig QUIET)
        if (PKG_CONFIG_FOUND)
            pkg_search_module(CRYPTOPP IMPORTED_TARGET libcryptopp libcrypto++)
            if (CRYPTOPP_FOUND)
                target_link_libraries(netjeep_cryptopp INTERFACE PkgConfig::CRYPTOPP)
                set(_cryptopp_found ON)
                message(STATUS "cryptopp: pkg-config ${CRYPTOPP_MODULE_NAME} ${CRYPTOPP_VERSION}")
            endif ()
        endif ()
    endif ()
endif ()

if (NOT _cryptopp_found)
    message(STATUS "cryptopp: downloading and building from source (first build takes a few minutes)")
    set(CRYPTOPP_BUILD_TESTING OFF CACHE BOOL "" FORCE)
    set(CRYPTOPP_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
            cryptopp-cmake
            URL https://github.com/abdes/cryptopp-cmake/archive/refs/tags/CRYPTOPP_8_9_0.tar.gz
    )
    FetchContent_MakeAvailable(cryptopp-cmake)
    target_link_libraries(netjeep_cryptopp INTERFACE cryptopp::cryptopp)
endif ()

# ---------------------------------------------------------------------------
# Compiler options
# ---------------------------------------------------------------------------
add_library(netjeep_options INTERFACE)
if (MSVC)
    target_compile_options(netjeep_options INTERFACE /utf-8 /bigobj /Zc:__cplusplus /permissive-)
endif ()

# ---------------------------------------------------------------------------
# netJeep
# ---------------------------------------------------------------------------
file(GLOB_RECURSE NETJEEP_SOURCES CONFIGURE_DEPENDS
        proxy/*.cc connection/*.cc cipher/*.cc router/*.cc proxy_manager/*.cc config/*.cc
)

add_library(netjeep_core STATIC ${NETJEEP_SOURCES})
target_include_directories(netjeep_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(netjeep_core PUBLIC
        netjeep_options
        netjeep_asio
        netjeep_cryptopp
        nlohmann_json::nlohmann_json
)

add_executable(netJeep main.cc)
target_link_libraries(netJeep PRIVATE netjeep_core)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if (NETJEEP_BUILD_TESTS)
    FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/releases/download/v1.15.2/googletest-1.15.2.tar.gz
    )
    # Windows: keep gtest on the same (dynamic) CRT as the rest of the project.
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()
    file(GLOB_RECURSE NETJEEP_TESTS CONFIGURE_DEPENDS test/*.cc)
    add_executable(test_netJeep ${NETJEEP_TESTS})
    target_link_libraries(test_netJeep PRIVATE netjeep_core GTest::gtest_main)

    include(GoogleTest)
    # Tests read config/test_config.json relative to the source root.
    gtest_discover_tests(test_netJeep
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            DISCOVERY_MODE PRE_TEST
    )
endif ()
