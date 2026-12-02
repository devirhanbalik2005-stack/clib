cmake_minimum_required(VERSION 3.25)

project(clib
    VERSION 0.1.0
    DESCRIPTION "Sammlung eigenstaendiger C11-Bibliotheken"
    LANGUAGES C)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR
        "Bitte nicht im Quellordner bauen. Beispiel: cmake --preset linux-gcc")
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(GNUInstallDirs)
include(ClibOptions)
include(ClibWarnings)
include(ClibTesting)
include(ClibAddLibrary)
include(ClibInstall)

if(CLIB_BUILD_TESTS)
    enable_testing()
endif()

# Werkzeuge zuerst: clib_meta prueft beim Build die Metadaten jeder Bibliothek.
if(CLIB_BUILD_TOOLS)
    add_subdirectory(tools/clib_meta)
endif()

# Bibliotheken in Abhaengigkeitsreihenfolge.
add_subdirectory(libs)
clib_add_registry()

if(CLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

clib_install_package()
clib_print_summary()
