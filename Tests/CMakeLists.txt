# Inside Tests/CMakeLists.txt


include(FetchContent)

# Download and configure GoogleTest.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(googletest)

# Build the test executable.
add_executable(UnitTests
    TestMain.cpp
    TestSupport.cpp
    DataFileTests.cpp
    EditorOutputTests.cpp
    EnemyTests.cpp
    PathfindingTests.cpp
    # Add additional test source files here.
)

# Link the engine and GoogleTest.
target_link_libraries(UnitTests
    PRIVATE
        Engine
	GameCore
        GTest::gtest_main
)

# The linker finds FMOD in Extern/FMOD/Lib, but the versioned files loaded at run time are in Extern/FMOD/lib.
# Only matters on Linux, where those are two folders. A sanitizer build always loads FMOD.
set_target_properties(UnitTests PROPERTIES BUILD_RPATH "${PROJECT_SOURCE_DIR}/Extern/FMOD/lib")

# The tests load the project's own data and images, so a copy can't hide a missing file.
target_compile_definitions(UnitTests PRIVATE TEST_PROJECT_DIR="${PROJECT_SOURCE_DIR}")

# Tile maps are read from next to the executable, so copy them there afresh on every build.
set(TEST_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>")
set_target_properties(UnitTests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${TEST_OUTPUT_DIR}")
add_custom_target(CopyTestTileMaps
    COMMAND ${CMAKE_COMMAND} -E remove_directory "${TEST_OUTPUT_DIR}/tilemaps"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/tilemaps" "${TEST_OUTPUT_DIR}/tilemaps"
    COMMENT "Copying tile maps for the tests")
add_dependencies(UnitTests CopyTestTileMaps)

# Copy the MSVC AddressSanitizer runtime if enabled.
if(MSVC AND ENABLE_ASAN)
    get_filename_component(MSVC_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)

    add_custom_command(TARGET UnitTests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${MSVC_BIN_DIR}/clang_rt.asan_dynamic-x86_64.dll"
            "$<TARGET_FILE_DIR:UnitTests>"
    )
endif()

# Automatically register individual GoogleTest cases with CTest.
include(GoogleTest)
gtest_discover_tests(UnitTests)
