# Writes the git commit of the build into a header, only when its content changes.
# Run at build time with: cmake -DREPO=<dir> -DOUT=<header> -P gitinfo.cmake
# Any git failure (no git, no .git, ownership check) gives an empty hash and never fails the build.
set(commit "")
set(dirty 0)
find_program(GIT_EXE git)
if(GIT_EXE)
    execute_process(
        COMMAND "${GIT_EXE}" -c safe.directory=* -C "${REPO}" rev-parse HEAD
        OUTPUT_VARIABLE rev OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE rc ERROR_QUIET)
    if(rc EQUAL 0 AND rev MATCHES "^[0-9a-f]+$")
        set(commit "${rev}")
        execute_process(
            COMMAND "${GIT_EXE}" -c safe.directory=* -C "${REPO}" status --porcelain --untracked-files=no
            OUTPUT_VARIABLE st RESULT_VARIABLE rc2 ERROR_QUIET)
        if(rc2 EQUAL 0 AND NOT "${st}" STREQUAL "")
            set(dirty 1)
        endif()
    endif()
endif()
set(content "/* Generated at build time by cmake/gitinfo.cmake. Do not edit. */\n#define HY_GIT_COMMIT \"${commit}\"\n#define HY_GIT_DIRTY ${dirty}\n")
set(old "")
if(EXISTS "${OUT}")
    file(READ "${OUT}" old)
endif()
if(NOT "${old}" STREQUAL "${content}")
    file(WRITE "${OUT}" "${content}")
endif()
