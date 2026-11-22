# Writes ${OUT} with the current git commit, at every build, and only touches it when the commit changed,
# so the About box always names the commit that was built (not the one CMake was configured at).
execute_process(COMMAND git rev-parse --short HEAD WORKING_DIRECTORY ${SRC}
    OUTPUT_VARIABLE commit OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT commit)
    set(commit "local")
endif()
execute_process(COMMAND git status --porcelain --untracked-files=no WORKING_DIRECTORY ${SRC}
    OUTPUT_VARIABLE dirty OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(dirty)
    set(commit "${commit}+")
endif()
set(text "#pragma once\n#define STIXMASTER_COMMIT \"${commit}\"\n")
if(EXISTS ${OUT})
    file(READ ${OUT} old)
endif()
if(NOT "${old}" STREQUAL "${text}")
    file(WRITE ${OUT} "${text}")
endif()
