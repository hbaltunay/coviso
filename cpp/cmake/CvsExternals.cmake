function(_cvs_ext_register target)
  set_property(GLOBAL APPEND PROPERTY CVS_EXT_TARGETS ${target})
endfunction()

function(_cvs_ext_config_add line)
  set_property(GLOBAL APPEND_STRING PROPERTY CVS_EXT_CONFIG "${line}\n")
endfunction()

# ==============================================================================
# GSTREAMER
# ==============================================================================

function(cvs_find_external_gstreamer out_var)
  set(${out_var} FALSE PARENT_SCOPE)
  find_package(PkgConfig QUIET)
  if(NOT PkgConfig_FOUND)
    return()
  endif()
  pkg_check_modules(CVS_GST QUIET IMPORTED_TARGET GLOBAL gstreamer-1.0)
  if(CVS_GST_FOUND)
    add_library(cvs_ext_gstreamer INTERFACE)
    target_link_libraries(cvs_ext_gstreamer INTERFACE PkgConfig::CVS_GST)
    set(${out_var} TRUE PARENT_SCOPE)
    _cvs_ext_register(cvs_ext_gstreamer)
    _cvs_ext_config_add("find_dependency(PkgConfig)")
    _cvs_ext_config_add("pkg_check_modules(CVS_GST REQUIRED QUIET IMPORTED_TARGET GLOBAL gstreamer-1.0)")
  endif()
endfunction()

function(cvs_find_external_component_gstreamer comp out_var)
  set(${out_var} FALSE PARENT_SCOPE)
  find_package(PkgConfig QUIET)
  if(NOT PkgConfig_FOUND)
    return()
  endif()
  string(MAKE_C_IDENTIFIER "${comp}" cid)
  pkg_check_modules(CVS_GST_${cid} QUIET IMPORTED_TARGET GLOBAL gstreamer-${comp}-1.0)
  if(CVS_GST_${cid}_FOUND)
    add_library(cvs_ext_gstreamer_${comp} INTERFACE)
    target_link_libraries(cvs_ext_gstreamer_${comp} INTERFACE
      cvs_ext_gstreamer PkgConfig::CVS_GST_${cid})
    set(${out_var} TRUE PARENT_SCOPE)
    _cvs_ext_register(cvs_ext_gstreamer_${comp})
    _cvs_ext_config_add("pkg_check_modules(CVS_GST_${cid} REQUIRED QUIET IMPORTED_TARGET GLOBAL gstreamer-${comp}-1.0)")
  endif()
endfunction()

# ==============================================================================
# OPENCV
# ==============================================================================

function(cvs_find_external_opencv out_var)
  set(${out_var} FALSE PARENT_SCOPE)
  find_package(OpenCV QUIET)
  if(OpenCV_FOUND)
    add_library(cvs_ext_opencv INTERFACE)
    if(OpenCV_INCLUDE_DIRS)
      target_include_directories(cvs_ext_opencv INTERFACE
        "$<BUILD_INTERFACE:${OpenCV_INCLUDE_DIRS}>")
    endif()
    target_link_libraries(cvs_ext_opencv INTERFACE ${OpenCV_LIBS})
    set(${out_var} TRUE PARENT_SCOPE)
    _cvs_ext_register(cvs_ext_opencv)
    _cvs_ext_config_add("find_dependency(OpenCV)")
  endif()
endfunction()

function(cvs_find_external_component_opencv comp out_var)
  set(${out_var} FALSE PARENT_SCOPE)
  if(TARGET opencv_${comp})
    add_library(cvs_ext_opencv_${comp} INTERFACE)
    target_link_libraries(cvs_ext_opencv_${comp} INTERFACE
      cvs_ext_opencv opencv_${comp})
    set(${out_var} TRUE PARENT_SCOPE)
    _cvs_ext_register(cvs_ext_opencv_${comp})
  endif()
endfunction()

# ==============================================================================
# NLOHMANN-JSON
# ==============================================================================

function(cvs_find_external_nlohmann_json out_var)
  set(${out_var} FALSE PARENT_SCOPE)
  find_package(nlohmann_json QUIET)
  if(nlohmann_json_FOUND)
    add_library(cvs_ext_nlohmann_json INTERFACE)
    target_link_libraries(cvs_ext_nlohmann_json INTERFACE nlohmann_json::nlohmann_json)
    set(${out_var} TRUE PARENT_SCOPE)
    _cvs_ext_register(cvs_ext_nlohmann_json)
    _cvs_ext_config_add("find_dependency(nlohmann_json)")
  endif()
endfunction()

# ==============================================================================
# SPDLOG
# ==============================================================================

function(cvs_find_external_spdlog out_var)
  set(${out_var} FALSE PARENT_SCOPE)
  find_package(spdlog QUIET)
  if(spdlog_FOUND)
    add_library(cvs_ext_spdlog INTERFACE)
    target_link_libraries(cvs_ext_spdlog INTERFACE spdlog::spdlog)
    set(${out_var} TRUE PARENT_SCOPE)
    _cvs_ext_register(cvs_ext_spdlog)
    _cvs_ext_config_add("find_dependency(spdlog)")
  endif()
endfunction()

# ==============================================================================
# CORE
# ==============================================================================

function(cvs_external_available token out_var)
  string(REGEX REPLACE ":.*$" "" name "${token}")
  set(comp "")
  if(token MATCHES "^[^:]+:(.+)$")
    set(comp "${CMAKE_MATCH_1}")
  endif()

  get_property(pkg_known GLOBAL PROPERTY CVS_EXTPKG_${name} SET)
  if(NOT pkg_known)
    if(NOT COMMAND cvs_find_external_${name})
      message(FATAL_ERROR
        "Unknown external dependency '${name}'. "
        "Define cvs_find_external_${name}() within cmake/CvsExternals.cmake.")
    endif()
    set(found FALSE)
    cmake_language(CALL cvs_find_external_${name} found)
    set_property(GLOBAL PROPERTY CVS_EXTPKG_${name} ${found})
    if(found)
      message(STATUS "External CVS dependency: ${name} found")
    else()
      message(STATUS "External CVS dependency: ${name} not found")
    endif()
  endif()
  get_property(pkg_found GLOBAL PROPERTY CVS_EXTPKG_${name})
  if(NOT pkg_found)
    set(${out_var} FALSE PARENT_SCOPE)
    return()
  endif()

  if(NOT comp)
    set(${out_var} TRUE PARENT_SCOPE)
    return()
  endif()

  string(MAKE_C_IDENTIFIER "${name}_${comp}" key)
  get_property(comp_known GLOBAL PROPERTY CVS_EXTCOMP_${key} SET)
  if(NOT comp_known)
    if(NOT COMMAND cvs_find_external_component_${name})
      message(FATAL_ERROR
        "'${token}' was requested, but component support for '${name}' is not defined. "
        "Define cvs_find_external_component_${name}() within cmake/CvsExternals.cmake.")
    endif()
    set(cfound FALSE)
    cmake_language(CALL cvs_find_external_component_${name} ${comp} cfound)
    set_property(GLOBAL PROPERTY CVS_EXTCOMP_${key} ${cfound})
    if(cfound)
      message(STATUS "External CVS dependency: ${name}:${comp} found")
    else()
      message(STATUS "External CVS dependency: ${name}:${comp} not found")
    endif()
  endif()
  get_property(comp_found GLOBAL PROPERTY CVS_EXTCOMP_${key})
  set(${out_var} ${comp_found} PARENT_SCOPE)
endfunction()

function(cvs_external_export)
  get_property(ext_targets GLOBAL PROPERTY CVS_EXT_TARGETS)
  if(ext_targets)
    install(TARGETS ${ext_targets} EXPORT covisoTargets)
  endif()
endfunction()