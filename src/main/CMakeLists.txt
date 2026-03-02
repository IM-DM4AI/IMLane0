add_imlane_library(imlane_main OBJECT main.cpp)

target_link_libraries(imlane_main 
    imlane_common 
    imlane_coordinator
)
