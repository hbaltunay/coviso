find_package(Python 3.13.11 EXACT REQUIRED COMPONENTS Interpreter Development.Module)
find_package(pybind11 CONFIG REQUIRED)
find_package(OpenCV REQUIRED)

pybind11_add_module(_native MODULE
    bindings.cpp
    bind_detect.cpp
    bind_sim.cpp
    bind_solution.cpp
    bind_tool.cpp)

target_link_libraries(_native PRIVATE cv::cv ${OpenCV_LIBS})

install(TARGETS _native LIBRARY DESTINATION coviso/_cpp COMPONENT python)

if(BUILD_SHARED_LIBS)
    if(APPLE)
        set_target_properties(_native PROPERTIES 
            INSTALL_RPATH "@loader_path"
            BUILD_WITH_INSTALL_RPATH TRUE
        )
    elseif(UNIX)
        set_target_properties(_native PROPERTIES 
            INSTALL_RPATH "$ORIGIN"
            BUILD_WITH_INSTALL_RPATH TRUE
        )
    endif()

    if(UNIX AND NOT APPLE)
        target_link_options(_native PRIVATE "-Wl,--disable-new-dtags")
    endif()
    
    install(TARGETS cv_core cv_detect cv_sim cv_solution cv_tool COMPONENT python
            LIBRARY DESTINATION coviso/_cpp
            RUNTIME DESTINATION coviso/_cpp)
endif()