cmake_minimum_required(VERSION 3.21)
project(cep-siggen
    VERSION 1.0.0
    DESCRIPTION "CEP Signature Generator Plugin"
    LANGUAGES CXX
)

# ─── Global Settings ─────────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MSVC-specific flags
if(MSVC)
    add_compile_options(
        /W4             # Warning level 4
        /WX-            # Don't treat warnings as errors (relax during dev)
        /MP             # Multi-processor compilation
        /utf-8          # Source and execution charset UTF-8
        /EHsc           # Standard C++ exception handling
        /GS             # Buffer security check
        /sdl            # Additional security checks
    )
    add_compile_definitions(
        _CRT_SECURE_NO_WARNINGS
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        UNICODE
        _UNICODE
    )
endif()

# ─── Dependencies ────────────────────────────────────────────────────────────
include(cmake/FetchZydis.cmake)

# ─── Plugin Library ──────────────────────────────────────────────────────────
set(CEP_SIGGEN_SOURCES
    src/main.cpp
    src/plugin_interface.cpp
    src/memory_reader.cpp
    src/instruction_decoder.cpp
    src/wildcarding_engine.cpp
    src/pattern_generator.cpp
    src/pattern_scanner.cpp
    src/fallback_finder.cpp
    src/signature_serializer.cpp
    src/clipboard_manager.cpp
    src/notification.cpp
    src/config.cpp
    src/logger.cpp
)

# Module definition file forces clean (undecorated) export names.
# Required for CE plugin loader to find CEPlugin_* exports on x86 (__stdcall).
set(CEP_SIGGEN_DEF_FILE "${CMAKE_CURRENT_SOURCE_DIR}/src/cep-siggen.def")

add_library(cep-siggen SHARED ${CEP_SIGGEN_SOURCES} ${CEP_SIGGEN_DEF_FILE})

target_include_directories(cep-siggen PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(cep-siggen PRIVATE
    Zydis
    Kernel32
    User32
    Psapi
)

# Output name based on architecture
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(CEP_SIGGEN_ARCH "x64")
    set_target_properties(cep-siggen PROPERTIES OUTPUT_NAME "cep-siggen_x64")
else()
    set(CEP_SIGGEN_ARCH "x86")
    set_target_properties(cep-siggen PROPERTIES OUTPUT_NAME "cep-siggen_x86")
endif()

# DLL exports via .def file or __declspec
# Output to build/bin/{Debug,Release}/ (shared across architectures)
set(CEP_SIGGEN_OUTPUT_DIR "${CMAKE_SOURCE_DIR}/build/bin")

set_target_properties(cep-siggen PROPERTIES
    PREFIX ""
    SUFFIX ".dll"
    RUNTIME_OUTPUT_DIRECTORY "${CEP_SIGGEN_OUTPUT_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CEP_SIGGEN_OUTPUT_DIR}/Debug"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CEP_SIGGEN_OUTPUT_DIR}/Release"
    LIBRARY_OUTPUT_DIRECTORY "${CEP_SIGGEN_OUTPUT_DIR}"
    LIBRARY_OUTPUT_DIRECTORY_DEBUG "${CEP_SIGGEN_OUTPUT_DIR}/Debug"
    LIBRARY_OUTPUT_DIRECTORY_RELEASE "${CEP_SIGGEN_OUTPUT_DIR}/Release"
)

# ─── Tests ───────────────────────────────────────────────────────────────────
option(CEP_SIGGEN_BUILD_TESTS "Build unit tests" ON)

if(CEP_SIGGEN_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ─── Install ─────────────────────────────────────────────────────────────────
install(TARGETS cep-siggen
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
)
install(FILES cep-siggen.ini.template DESTINATION bin RENAME cep-siggen.ini)
