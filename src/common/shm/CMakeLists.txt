set(COMMON_SHM_SRCS
    managed_sync_rw_shm.cpp
    arrow_cpp_exchange.cpp
)

set(COMMON_NANO_SHM_SRCS 
    managed_sync_rw_shm.cpp
    arrow_c_exchange.cpp
)

add_imlane_library(
    imlane_common_shm
    OBJECT
    ${COMMON_SHM_SRCS}
)

add_dbend_library(
    dbend_shm
    OBJECT
    ${COMMON_SHM_SRCS}
)

add_dbend_library(
    dbend_nano_shm
    OBJECT
    ${COMMON_NANO_SHM_SRCS}
)

target_link_libraries(imlane_common_shm
    fmt::fmt
    Arrow::arrow_shared
)

target_link_libraries(dbend_nano_shm  
    fmt::fmt-header-only
    imlane_nanoarrow
    imlane_nanoarrow_headers
)

set(ALL_OBJECT_FILES
    ${ALL_OBJECT_FILES} $<TARGET_OBJECTS:imlane_common_shm> PARENT_SCOPE)

set(DBEND_OBJECT_FILES_CXX
    ${DBEND_OBJECT_FILES_CXX} $<TARGET_OBJECTS:dbend_shm> PARENT_SCOPE)

set(DBEND_OBJECT_FILES_C
    ${DBEND_OBJECT_FILES_C} $<TARGET_OBJECTS:dbend_nano_shm> PARENT_SCOPE)
