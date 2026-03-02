# don't export any symbols from the third party stuff
set(CMAKE_C_VISIBILITY_PRESET hidden)

# add libuv dependency
add_subdirectory(libuv)

# add msgpack-c dependency
set(MSGPACK_USE_STATIC_BOOST ON)
add_subdirectory(msgpack)
add_library(imlane_msgpack INTERFACE)
target_include_directories(imlane_msgpack INTERFACE 
    $<BUILD_INTERFACE:${IM_3rd_DIR}/msgpack/include> 
    $<INSTALL_INTERFACE:include>
)
# include_directories(${IM_3rd_DIR}/msgpack/include)

# add pybind11 dependency
add_subdirectory(pybind11 EXCLUDE_FROM_ALL)
add_library(imlane_pybind INTERFACE)
target_include_directories(imlane_pybind INTERFACE ${IM_3rd_DIR}/pybind11/include)
message(STATUS "Python executable path: ${PYTHON_EXECUTABLE}")

# add fmt dependency
# add_subdirectory(fmt EXCLUDE_FROM_ALL)

# add concurrentqueue dependency
add_library(imlane_concurrentqueue INTERFACE)
target_include_directories(imlane_concurrentqueue INTERFACE
    $<BUILD_INTERFACE:${IM_3rd_DIR}/concurrentqueue/include>
    $<INSTALL_INTERFACE:include>
)
install(DIRECTORY ${IM_3rd_DIR}/concurrentqueue/include/concurrentqueue 
    DESTINATION include
    COMPONENT development 
)
# include_directories(${IM_3rd_DIR}/concurrentqueue/include)

# add nanoarrow dependancy
add_subdirectory(nanoarrow)
add_library(imlane_nanoarrow_headers INTERFACE)
target_include_directories(imlane_nanoarrow_headers INTERFACE
    $<BUILD_INTERFACE:${IM_3rd_DIR}/nanoarrow/include>
    $<INSTALL_INTERFACE:include>
)

install(DIRECTORY ${IM_3rd_DIR}/nanoarrow/include/nanoarrow  
    DESTINATION include
    COMPONENT development 
)
