include(CMakePackageConfigHelpers)

function(add_imlane_library NAME MODE)
    set(SRCS ${ARGN})
    add_library(${NAME} ${MODE} ${SRCS})
endfunction()


function(add_dbend_library NAME MODE)
    set(SRCS ${ARGN})
    add_library(${NAME} ${MODE} ${SRCS})
endfunction()
