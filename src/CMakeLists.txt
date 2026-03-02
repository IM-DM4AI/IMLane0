set(IM_PY_EXECUTOR_NAME "py_exec_instance")

add_definitions(-DPY_EXECUTOR_NAME="${IM_PY_EXECUTOR_NAME}")


include(${IM_SOURCE_DIR}/cmake/FindPyPackages.cmake)

set(PYARROW_LIBRARIES
    arrow_python
)

set(PYARROW_INCLUDE_DIRS ${PYARROW_INCLUDE_DIR})
set(PYARROW_LIB_DIRS ${PYARROW_LIB_DIR})

if(BUILD_IMLANE_SERVER)
    add_subdirectory(main)
    add_subdirectory(coordinator)
    add_subdirectory(backend)
endif()

add_subdirectory(common)
add_subdirectory(dbend)

if(BUILD_IMLANE_SERVER)

    add_library(imlane_static STATIC ${ALL_OBJECT_FILES})

    target_link_libraries(imlane_static
        libuv::libuv
        Boost::system 
        rt
        Boost::program_options
    )
    add_executable(imlane $<TARGET_OBJECTS:imlane_main>)
    target_link_libraries(imlane imlane_static)
    target_link_libraries(imlane ray_executor arrow_python)
    set_target_properties(imlane PROPERTIES
    INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib;${PYARROW_LIB_DIR}"
    )
endif()


install(DIRECTORY ${IM_SOURCE_DIR}/include/dbend
    DESTINATION ${CMAKE_INSTALL_PREFIX}/include/
    COMPONENT development 
)

install(DIRECTORY ${IM_SOURCE_DIR}/include/common
    DESTINATION ${CMAKE_INSTALL_PREFIX}/include/
    COMPONENT development 
)

if(BUILD_IMLANE_SERVER)
    install(TARGETS imlane
        RUNTIME DESTINATION bin
        COMPONENT runtime)

    install(TARGETS ${IM_PY_EXECUTOR_NAME}
        RUNTIME DESTINATION bin/backend
        COMPONENT runtime)
endif()
