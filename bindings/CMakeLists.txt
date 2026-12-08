find_package(Python 3.13.11 EXACT REQUIRED COMPONENTS Interpreter Development.Module)
find_package(pybind11 CONFIG REQUIRED)
find_package(OpenCV REQUIRED)

pybind11_add_module(_cvs MODULE
    bindings.cpp
    bind_detect.cpp
    bind_sim.cpp
    bind_solution.cpp
    bind_tool.cpp)

target_link_libraries(_cvs PRIVATE cvs::cvs ${OpenCV_LIBS})

install(TARGETS _cvs LIBRARY DESTINATION coviso/_cpp COMPONENT python)

if(BUILD_SHARED_LIBS)
    if(APPLE)
        set_target_properties(_cvs PROPERTIES 
            INSTALL_RPATH "@loader_path"
            BUILD_WITH_INSTALL_RPATH TRUE
        )
    elseif(UNIX)
        set_target_properties(_cvs PROPERTIES 
            INSTALL_RPATH "$ORIGIN"
            BUILD_WITH_INSTALL_RPATH TRUE
        )
    endif()

    if(UNIX AND NOT APPLE)
        target_link_options(_cvs PRIVATE "-Wl,--disable-new-dtags")
    endif()
    
    install(TARGETS cvs_core cvs_detect cvs_sim cvs_solution cvs_tool COMPONENT python
            LIBRARY DESTINATION coviso/_cpp
            RUNTIME DESTINATION coviso/_cpp)
endif()