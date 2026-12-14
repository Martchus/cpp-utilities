cmake_minimum_required(VERSION 3.17.0 FATAL_ERROR)

# prevent multiple inclusion
if (DEFINED TOOLING_MODULE_LOADED)
    return()
endif ()
set(TOOLING_MODULE_LOADED YES)

function (find_host_tool NAME)
    set(OPTIONAL_ARGS REQUIRED)
    set(ONE_VALUE_ARGS
        OUTPUT_VARIABLE
        DEPENDS_VARIABLE
        FOUND_VARIABLE
        CACHE_VARIABLE
        LIBEXEC_DIR)
    set(MULTI_VALUE_ARGS FALLBACK_PROGRAMS)
    cmake_parse_arguments(ARGS "${OPTIONAL_ARGS}" "${ONE_VALUE_ARGS}" "${MULTI_VALUE_ARGS}" ${ARGN})

    string(TOUPPER "${NAME}" NAME_UPPER)

    # determine cache variable name
    if (ARGS_CACHE_VARIABLE)
        set(CACHE_VAR "${ARGS_CACHE_VARIABLE}")
    else ()
        set(CACHE_VAR "${NAME_UPPER}_PATH")
    endif ()

    # set default output / found variable names
    if (NOT ARGS_OUTPUT_VARIABLE)
        set(ARGS_OUTPUT_VARIABLE "${CACHE_VAR}")
    endif ()
    if (NOT ARGS_FOUND_VARIABLE)
        set(ARGS_FOUND_VARIABLE "${NAME_UPPER}_FOUND")
    endif ()

    # determine default path (check libexec directory if cross-compiling or target not present)
    if ((NOT TARGET "${NAME}" OR CMAKE_CROSSCOMPILING) AND ARGS_LIBEXEC_DIR AND EXISTS "${ARGS_LIBEXEC_DIR}/${NAME}")
        set(DEFAULT_PATH "${ARGS_LIBEXEC_DIR}/${NAME}")
    else ()
        set(DEFAULT_PATH "${NAME}")
    endif ()
    set(${CACHE_VAR}
        "${DEFAULT_PATH}"
        CACHE FILEPATH "specifies the path of ${NAME}")

    # resolve executable and dependency
    set(FOUND FALSE)
    set(EXECUTABLE "")
    set(DEPENDS "")

    if (TARGET "${${CACHE_VAR}}" AND NOT CMAKE_CROSSCOMPILING)
        set(FOUND TRUE)
        set(EXECUTABLE "${${CACHE_VAR}}")
        set(DEPENDS "${${CACHE_VAR}}")
    elseif (EXISTS "${${CACHE_VAR}}")
        set(FOUND TRUE)
        set(EXECUTABLE "${${CACHE_VAR}}")
        set(DEPENDS "${${CACHE_VAR}}")
    else ()
        find_program(${NAME_UPPER}_BIN "${${CACHE_VAR}}")
        if (${NAME_UPPER}_BIN)
            set(FOUND TRUE)
            set(EXECUTABLE "${${NAME_UPPER}_BIN}")
        elseif (ARGS_FALLBACK_PROGRAMS)
            foreach (FALLBACK IN LISTS ARGS_FALLBACK_PROGRAMS)
                string(TOUPPER "${FALLBACK}" FALLBACK_UPPER)
                find_program(${FALLBACK_UPPER}_BIN "${FALLBACK}")
                if (${FALLBACK_UPPER}_BIN)
                    set(FOUND TRUE)
                    set(EXECUTABLE "${${FALLBACK_UPPER}_BIN}")
                    break ()
                endif ()
            endforeach ()
        endif ()
    endif ()

    if (NOT FOUND AND ARGS_REQUIRED)
        message(FATAL_ERROR "Unable to find ${NAME} or fallbacks, set ${CACHE_VAR} to the path of the executable.")
    endif ()

    # propagate results to parent scope
    set(${ARGS_FOUND_VARIABLE}
        "${FOUND}"
        PARENT_SCOPE)
    set(${ARGS_OUTPUT_VARIABLE}
        "${EXECUTABLE}"
        PARENT_SCOPE)
    if (ARGS_DEPENDS_VARIABLE)
        set(${ARGS_DEPENDS_VARIABLE}
            "${DEPENDS}"
            PARENT_SCOPE)
    endif ()
endfunction ()
