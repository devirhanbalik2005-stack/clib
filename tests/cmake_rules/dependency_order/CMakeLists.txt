# Regeltest: diese Konfiguration MUSS mit einer bestimmten Meldung scheitern.
# Wird von tests/CMakeLists.txt als Test cmake_rules.dependency_order ausgefuehrt.
cmake_minimum_required(VERSION 3.25)
project(clib_rule_dependency_order LANGUAGES NONE)

list(APPEND CMAKE_MODULE_PATH "${CLIB_CMAKE_DIR}")
include(ClibOptions)
include(ClibWarnings)
include(ClibTesting)
include(ClibAddLibrary)

clib_add_library(NAME statistics VERSION 1.0.0 SOURCES dummy.c DEPENDS sort)
