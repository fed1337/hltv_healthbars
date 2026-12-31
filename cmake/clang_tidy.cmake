if (NOT SRC_DIR OR NOT BINARY_DIR)
    message(FATAL_ERROR "SRC_DIR and BINARY_DIR are required")
endif ()

if (NOT EXISTS "${BINARY_DIR}/compile_commands.json")
    message(FATAL_ERROR "compile_commands.json not found in ${BINARY_DIR}. Configure with Ninja and CMAKE_EXPORT_COMPILE_COMMANDS=ON.")
endif ()

find_program(CLANG_TIDY_EXE NAMES clang-tidy clang-tidy-20 clang-tidy-19 clang-tidy-18)
if (NOT CLANG_TIDY_EXE)
    message(FATAL_ERROR "clang-tidy was not found on PATH")
endif ()

file(GLOB_RECURSE TIDY_FILES "${SRC_DIR}/*.cpp")
if (NOT TIDY_FILES)
    message(FATAL_ERROR "No .cpp files found in ${SRC_DIR}")
endif ()

set(TIDY_ARGS -p "${BINARY_DIR}" --quiet)
if (CMAKE_HOST_WIN32)
    # compile_commands.json points at MSVC PCH files that clang cannot read.
    list(APPEND TIDY_ARGS --extra-arg=/Y-)
endif ()

execute_process(
        COMMAND "${CLANG_TIDY_EXE}" ${TIDY_ARGS} ${TIDY_FILES}
        RESULT_VARIABLE result
)

if (NOT result EQUAL 0)
    message(FATAL_ERROR "clang-tidy failed with exit code ${result}")
endif ()
