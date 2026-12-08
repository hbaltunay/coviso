list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

option(CVS_BUILD_TESTS "Compile the tests (requires GoogleTest)" OFF)
set(CVS_BUILD_LIST "" CACHE STRING "Modules to be compiled, separated by ';' (empty = all). Dependencies are added automatically.")

include(GNUInstallDirs)
include(GenerateExportHeader)
include(CMakePackageConfigHelpers)
include(CvsCompilerOptions)
include(CvsExternals)
include(CvsModule)
include(CvsResolve)

if(CVS_BUILD_TESTS)
  enable_testing()
  find_package(GTest REQUIRED)
  include(GoogleTest)
endif()

# ==============================================================================
# DISCOVER
# ==============================================================================

set(CVS_MODULES_DISCOVERED "" CACHE INTERNAL "")
set(CVS_INITIAL_PASS ON)

file(GLOB subdirs RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/modules"
     "${CMAKE_CURRENT_SOURCE_DIR}/modules/*")

foreach(m IN LISTS subdirs)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/modules/${m}/CMakeLists.txt")
    add_subdirectory(modules/${m} "${CMAKE_CURRENT_BINARY_DIR}/.discovery/${m}")
  endif()
endforeach()

set(CVS_INITIAL_PASS OFF)

# ==============================================================================
# RESOLVE
# ==============================================================================

cvs_resolve_modules(CVS_MODULES)
set(CVS_MODULES_ENABLED "${CVS_MODULES}" CACHE INTERNAL "")

message(STATUS "CVS modules (build order): ${CVS_MODULES}")
foreach(m IN LISTS CVS_MODULES)
  message(STATUS "  ${m} -> ${CVS_MODULE_${m}_DEPS}")
endforeach()

# ==============================================================================
# MODULES
# ==============================================================================

foreach(m IN LISTS CVS_MODULES)
  add_subdirectory(modules/${m})
endforeach()

add_library(cvs_all INTERFACE)
add_library(cvs::cvs ALIAS cvs_all)
foreach(m IN LISTS CVS_MODULES)
  target_link_libraries(cvs_all INTERFACE cvs_${m})
endforeach()
set_target_properties(cvs_all PROPERTIES EXPORT_NAME cvs)
install(TARGETS cvs_all EXPORT covisoTargets)
cvs_external_export()

# ==============================================================================
# INSTALL
# ==============================================================================

get_property(CVS_EXT_CONFIG GLOBAL PROPERTY CVS_EXT_CONFIG)

install(EXPORT covisoTargets
        NAMESPACE cvs::
        FILE covisoTargets.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/coviso)

configure_package_config_file(
  cmake/covisoConfig.cmake.in
  "${CMAKE_CURRENT_BINARY_DIR}/covisoConfig.cmake"
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/coviso)
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/covisoConfigVersion.cmake"
  COMPATIBILITY SameMajorVersion)
install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/covisoConfig.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/covisoConfigVersion.cmake"
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/coviso)

# ==============================================================================
# APPS
# ==============================================================================

add_subdirectory(apps)