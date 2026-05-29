# ─── Test Dependencies ────────────────────────────────────────────────────────
include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
    GIT_SHALLOW    TRUE
)

# Prevent overriding parent project's compiler/linker settings on Windows
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

include(GoogleTest)

# ─── Shared source sets for tests ─────────────────────────────────────────────

set(SRC ${CMAKE_SOURCE_DIR}/src)

# Core sources needed by most tests (no DllMain to avoid entry point conflicts)
set(CORE_SOURCES
    ${SRC}/plugin_interface.cpp
    ${SRC}/instruction_decoder.cpp
    ${SRC}/wildcarding_engine.cpp
    ${SRC}/pattern_generator.cpp
    ${SRC}/pattern_scanner.cpp
    ${SRC}/fallback_finder.cpp
    ${SRC}/signature_serializer.cpp
    ${SRC}/memory_reader.cpp
    ${SRC}/clipboard_manager.cpp
    ${SRC}/notification.cpp
    ${SRC}/config.cpp
    ${SRC}/logger.cpp
)

# ─── Test Targets ─────────────────────────────────────────────────────────────

# Wildcarding engine tests
add_executable(test_wildcarding
    test_wildcarding.cpp
    ${SRC}/instruction_decoder.cpp
    ${SRC}/wildcarding_engine.cpp
    ${SRC}/logger.cpp
)
target_link_libraries(test_wildcarding PRIVATE GTest::gtest_main Zydis)
target_include_directories(test_wildcarding PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${SRC}
)
gtest_discover_tests(test_wildcarding)

# Pattern scanner tests
add_executable(test_pattern_scanner
    test_pattern_scanner.cpp
    ${CORE_SOURCES}
)
target_link_libraries(test_pattern_scanner PRIVATE GTest::gtest_main Zydis Kernel32 User32 Psapi)
target_include_directories(test_pattern_scanner PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${SRC}
)
gtest_discover_tests(test_pattern_scanner)

# Serializer tests
add_executable(test_serializer
    test_serializer.cpp
    ${SRC}/signature_serializer.cpp
    ${SRC}/logger.cpp
)
target_link_libraries(test_serializer PRIVATE GTest::gtest_main Zydis)
target_include_directories(test_serializer PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${SRC}
)
gtest_discover_tests(test_serializer)

# Fallback finder tests
add_executable(test_fallback
    test_fallback.cpp
    ${CORE_SOURCES}
)
target_link_libraries(test_fallback PRIVATE GTest::gtest_main Zydis Kernel32 User32 Psapi)
target_include_directories(test_fallback PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${SRC}
)
gtest_discover_tests(test_fallback)

# Integration tests (end-to-end pipeline)
add_executable(test_integration
    test_integration.cpp
    ${SRC}/instruction_decoder.cpp
    ${SRC}/wildcarding_engine.cpp
    ${SRC}/signature_serializer.cpp
    ${SRC}/logger.cpp
)
target_link_libraries(test_integration PRIVATE GTest::gtest_main Zydis)
target_include_directories(test_integration PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${SRC}
)
gtest_discover_tests(test_integration)
