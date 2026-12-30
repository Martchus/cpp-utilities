# prevent multiple inclusion
if (DEFINED EXPORT_VARIABLES_MODULE_LOADED)
    return()
endif ()
set(EXPORT_VARIABLES_MODULE_LOADED YES)

# provide variables for other projects built as part of the same subdirs project to access files from this project
macro (export_project_variables META_PROJECT_NAME META_PROJECT_VARNAME_UPPER)
    get_directory_property(HAS_PARENT PARENT_DIRECTORY)
    if (HAS_PARENT)
        message(STATUS "exporting: ${META_PROJECT_VARNAME_UPPER}_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}")
        if (NOT ${META_PROJECT_VARNAME_UPPER}_SOURCE_DIR)
            set(${META_PROJECT_VARNAME_UPPER}_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
        endif ()
        if (NOT ${META_PROJECT_VARNAME_UPPER}_BINARY_DIR)
            set(${META_PROJECT_VARNAME_UPPER}_BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}")
        endif ()
        if (NOT ${META_PROJECT_NAME}_DIR)
            set(${META_PROJECT_NAME}_DIR "${CMAKE_CURRENT_BINARY_DIR}")
        endif ()
        foreach (VARIABLE ${META_PROJECT_VARNAME_UPPER}_SOURCE_DIR ${META_PROJECT_VARNAME_UPPER}_BINARY_DIR
                          ${META_PROJECT_NAME}_DIR)
            set(${VARIABLE}
                ${${VARIABLE}}
                PARENT_SCOPE)
        endforeach ()

        set(RUNTIME_LIBRARY_PATH
            "${CMAKE_CURRENT_BINARY_DIR}" ${RUNTIME_LIBRARY_PATH}
            PARENT_SCOPE)
    endif ()
endmacro ()
