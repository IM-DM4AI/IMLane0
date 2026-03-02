set(EXECUTOR_INSTANCE_SRCS
../py_code_manager.cpp
py_executor.cpp
run_executor.cpp)

add_executable(${IM_PY_EXECUTOR_NAME} ${EXECUTOR_INSTANCE_SRCS})
message(STATUS "Set python executor name: " ${IM_PY_EXECUTOR_NAME})

target_include_directories(${IM_PY_EXECUTOR_NAME}  PUBLIC ${PYARROW_INCLUDE_DIR})

target_link_directories(${IM_PY_EXECUTOR_NAME}  PUBLIC ${PYARROW_LIB_DIR})

target_compile_options(${IM_PY_EXECUTOR_NAME} PRIVATE -fvisibility=hidden)

target_link_libraries(${IM_PY_EXECUTOR_NAME} 
    imlane_common 
    imlane_common_shm
    arrow_python
    pybind11::embed
    Boost::system
    Boost::program_options 
    rt
)

set_target_properties(${IM_PY_EXECUTOR_NAME} PROPERTIES
    INSTALL_RPATH "${PYARROW_LIB_DIR}"
)
