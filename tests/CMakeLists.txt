
include(Catch)

# ---------------------------------------------------------------------------
# Automatically discover all unit test source files.
# ---------------------------------------------------------------------------

file(
    GLOB_RECURSE VISHWAKARMA_TEST_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

# ---------------------------------------------------------------------------
# Test executable
# ---------------------------------------------------------------------------

add_executable(vishwakarma_tests
    ${VISHWAKARMA_TEST_SOURCES}
)

# ---------------------------------------------------------------------------
# Test include directories
# ---------------------------------------------------------------------------

target_include_directories(vishwakarma_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/samples"
    "${PROJECT_SOURCE_DIR}/src/backends/opengl"
)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------

target_link_libraries(vishwakarma_tests PRIVATE
    Vishwakarma::Graphics
    Catch2::Catch2WithMain
)

# ---------------------------------------------------------------------------
# Compiler warnings
# ---------------------------------------------------------------------------

vishwakarma_set_warnings(vishwakarma_tests)

# ---------------------------------------------------------------------------
# Catch2 test discovery
# ---------------------------------------------------------------------------

catch_discover_tests(vishwakarma_tests)
