set(RAY_EXECUTOR_SRCS
../py_code_manager.cpp  
ray_executor.cpp
)

add_library(ray_executor STATIC ${RAY_EXECUTOR_SRCS})

target_include_directories(ray_executor PUBLIC ${PYARROW_INCLUDE_DIR})

target_link_directories(ray_executor  PUBLIC ${PYARROW_LIB_DIR})

target_link_libraries(ray_executor PUBLIC 
 imlane_concurrentqueue 
 imlane_common 
 imlane_common_shm
 arrow_python
 pybind11::embed
 Boost::system
 rt
)

set_target_properties(ray_executor PROPERTIES
    INSTALL_RPATH "${PYARROW_LIB_DIR}"
)

install(TARGETS ray_executor
    RUNTIME DESTINATION lib
    LIBRARY DESTINATION lib
    COMPONENT runtime
)
