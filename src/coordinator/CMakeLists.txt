add_imlane_library(
    imlane_coordinator 
    OBJECT
    coordinator.cpp
    func_manager.cpp
    lane_manager.cpp
    task_scheduler.cpp
    gateway_server.cpp
    backend_executor.cpp
    proxy_executor.cpp
    directory_layout.cpp
)

target_link_libraries(imlane_coordinator PUBLIC 
 imlane_concurrentqueue 
 imlane_common 
 ray_executor
 pybind11::embed
)

set(ALL_OBJECT_FILES
    ${ALL_OBJECT_FILES} $<TARGET_OBJECTS:imlane_coordinator> PARENT_SCOPE)

