add_subdirectory(c)
add_subdirectory(cpp)

set(DBEND_SRC_FILES 
    dbend_client.cpp
)

add_library(dbendrt_cxx SHARED ${DBEND_SRC_FILES} ${DBEND_OBJECT_FILES_CXX})
add_library(dbendrt_cxx_a ${DBEND_SRC_FILES} ${DBEND_OBJECT_FILES_CXX})

add_library(dbendrt_c SHARED ${DBEND_SRC_FILES} ${DBEND_OBJECT_FILES_C})
add_library(dbendrt_c_a ${DBEND_SRC_FILES} ${DBEND_OBJECT_FILES_C})


target_link_libraries(dbendrt_cxx 
    PUBLIC
    imlane_msgpack
    imlane_concurrentqueue
    Arrow::arrow_shared 
    uv
)

target_link_libraries(dbendrt_c 
    PUBLIC
    imlane_msgpack
    imlane_concurrentqueue 
    imlane_nanoarrow
    imlane_nanoarrow_headers
    uv
)

target_link_libraries(dbendrt_cxx_a  
    PUBLIC
    imlane_msgpack
    imlane_concurrentqueue
    uv_a
)

target_link_libraries(dbendrt_c_a 
    PUBLIC
    imlane_msgpack
    imlane_concurrentqueue
    imlane_nanoarrow
    imlane_nanoarrow_headers 
    uv_a
)

install(TARGETS 
    imlane_msgpack
    imlane_concurrentqueue 
    imlane_nanoarrow_headers 
    imlane_nanoarrow
    uv 
    uv_a
    dbendrt_cxx 
    dbendrt_cxx_a
    dbendrt_c
    dbendrt_c_a
    EXPORT "${IM_EXPORT_NAME}" 
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
    COMPONENT runtime
)

set_target_properties(dbendrt_cxx PROPERTIES
    INSTALL_RPATH ${CMAKE_INSTALL_PREFIX}/lib
)

set_target_properties(dbendrt_c PROPERTIES
    INSTALL_RPATH ${CMAKE_INSTALL_PREFIX}/lib
)
