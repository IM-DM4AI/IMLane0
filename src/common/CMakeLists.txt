add_subdirectory(shm)

set(COMMON_SRCS
    config.cpp
    logger.cpp
    exception.cpp
    messages.cpp
)

add_imlane_library(
    imlane_common
    OBJECT
    ${COMMON_SRCS}
)

set(DBEND_COMMON_SRCS
    exception.cpp
)

add_dbend_library(
    dbend_common
    OBJECT
    ${DBEND_COMMON_SRCS}
)

target_link_libraries(imlane_common 
    Threads::Threads 
    fmt::fmt
    imlane_msgpack 
    imlane_nanoarrow_headers 
    imlane_nanoarrow
)

set(ALL_OBJECT_FILES
    ${ALL_OBJECT_FILES} $<TARGET_OBJECTS:imlane_common> PARENT_SCOPE)

set(DBEND_OBJECT_FILES_CXX
    ${DBEND_OBJECT_FILES_CXX} $<TARGET_OBJECTS:dbend_common> PARENT_SCOPE)

set(DBEND_OBJECT_FILES_C
    ${DBEND_OBJECT_FILES_C} $<TARGET_OBJECTS:dbend_common> PARENT_SCOPE)