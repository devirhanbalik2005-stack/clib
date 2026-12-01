# Bibliotheken in Abhaengigkeitsreihenfolge einbinden (unten zuerst).
# Ein Modul wird nur eingebunden, wenn sein Ordner existiert (ab AP 2)
# und CLIB_WITH_<modul> nicht ausgeschaltet ist.

foreach(module IN LISTS CLIB_KNOWN_MODULES)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${module}/CMakeLists.txt")
        continue()
    endif()
    if(NOT module STREQUAL "core" AND NOT CLIB_WITH_${module})
        message(STATUS "clib: ${module} abgeschaltet (CLIB_WITH_${module}=OFF)")
        continue()
    endif()
    add_subdirectory(${module})
endforeach()
