if (NOT SRC_DIR)
    message(FATAL_ERROR "SRC_DIR is required")
endif ()

find_program(CLANG_FORMAT_EXE NAMES clang-format clang-format-20 clang-format-19 clang-format-18)
if (NOT CLANG_FORMAT_EXE)
    message(FATAL_ERROR "clang-format was not found on PATH")
endif ()

file(GLOB_RECURSE FORMAT_FILES
        "${SRC_DIR}/*.cpp"
        "${SRC_DIR}/*.h"
)
if (NOT FORMAT_FILES)
    message(FATAL_ERROR "No source files found in ${SRC_DIR}")
endif ()

if (FIX)
    execute_process(
            COMMAND "${CLANG_FORMAT_EXE}" -i ${FORMAT_FILES}
            RESULT_VARIABLE result
    )
else ()
    execute_process(
            COMMAND "${CLANG_FORMAT_EXE}" --dry-run --Werror ${FORMAT_FILES}
            RESULT_VARIABLE result
    )
endif ()

if (NOT result EQUAL 0)
    message(FATAL_ERROR "clang-format failed with exit code ${result}")
endif ()
