# clib_add_library(): einziger Weg, eine clib-Bibliothek anzulegen.
include_guard(GLOBAL)

# Erlaubte Abhaengigkeiten je Modul (verbindlich laut Architekturplan).
# Eine neue Kante braucht zuerst einen Eintrag im Plan und dann hier.
set(_CLIB_ALLOWED_DEPS_core            "")
set(_CLIB_ALLOWED_DEPS_memory          "core")
set(_CLIB_ALLOWED_DEPS_array           "core")
set(_CLIB_ALLOWED_DEPS_sort            "core")
set(_CLIB_ALLOWED_DEPS_statistics      "core;sort")
set(_CLIB_ALLOWED_DEPS_data_structures "core")
set(_CLIB_ALLOWED_DEPS_database        "core")
set(_CLIB_ALLOWED_DEPS_selftest        "")   # nur Selbsttest des Build-Systems

set(_CLIB_VERSION_TEMPLATE "${CMAKE_CURRENT_LIST_DIR}/clib_version.h.in")
set(_CLIB_EXPORT_TEMPLATE "${CMAKE_CURRENT_LIST_DIR}/clib_export.h.in")

# clib_add_library(
#     NAME <modul>                 Modulname, z. B. sort
#     VERSION <x.y.z>              Version der Bibliothek
#     SOURCES <dateien...>         neue Quelldateien (volles Warnprofil)
#     [LEGACY_SOURCES <dateien...>] Bestandscode: Warnungen werden nicht zu Fehlern
#     [DEPENDS <module...>]        andere clib-Module (ohne clib::-Praefix)
#     [SYSTEM_LIBS <libs...>]      z. B. m (wird unter Windows uebersprungen)
#     [TESTS <dateien...>]         Testquellen; Label aus dem Unterordner
#     [EXAMPLES <dateien...>]      Beispiele; laufen als Test
#     [RAW_ALLOCATION_ALLOWED <dateien...>]  duerfen malloc/free direkt rufen (nur core)
#     [NO_INSTALL])                nicht installieren (Selbsttests)
#
# Ergebnis: Ziel clib_<modul>, Alias clib::<modul>, Header
# clib/<modul>_version.h und clib/<modul>_export.h (Makro CLIB_<MODUL>_API),
# Installationsregeln, CTest-Eintraege.
function(clib_add_library)
    cmake_parse_arguments(PARSE_ARGV 0 ARG "NO_INSTALL" "NAME;VERSION"
        "SOURCES;LEGACY_SOURCES;DEPENDS;SYSTEM_LIBS;TESTS;EXAMPLES;RAW_ALLOCATION_ALLOWED")

    # ---- Pruefungen -------------------------------------------------------
    if(NOT ARG_NAME OR NOT ARG_VERSION)
        message(FATAL_ERROR "clib_add_library: NAME und VERSION sind Pflicht.")
    endif()
    if(NOT ARG_SOURCES AND NOT ARG_LEGACY_SOURCES)
        message(FATAL_ERROR "clib_add_library(${ARG_NAME}): keine Quelldateien.")
    endif()
    if(NOT DEFINED _CLIB_ALLOWED_DEPS_${ARG_NAME})
        message(FATAL_ERROR
            "clib_add_library: Modul '${ARG_NAME}' ist nicht im Architekturplan vorgesehen.")
    endif()
    if(ARG_NAME STREQUAL "selftest" AND NOT CLIB_BUILD_SELFTEST)
        message(FATAL_ERROR "clib_add_library: 'selftest' nur mit CLIB_BUILD_SELFTEST=ON.")
    endif()
    if(NOT ARG_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
        message(FATAL_ERROR "clib_add_library(${ARG_NAME}): VERSION muss x.y.z sein.")
    endif()

    foreach(dep IN LISTS ARG_DEPENDS)
        if(NOT dep IN_LIST _CLIB_ALLOWED_DEPS_${ARG_NAME})
            message(FATAL_ERROR
                "clib_add_library(${ARG_NAME}): Abhaengigkeit '${dep}' ist nicht erlaubt. "
                "Erlaubt: '${_CLIB_ALLOWED_DEPS_${ARG_NAME}}'. "
                "Neue Kanten brauchen einen Eintrag im Architekturplan.")
        endif()
        # Abhaengigkeiten muessen vorher definiert sein. Damit sind Zyklen
        # ausgeschlossen: eine Bibliothek kann nur auf bereits Vorhandenes zeigen.
        if(NOT TARGET clib_${dep})
            message(FATAL_ERROR
                "clib_add_library(${ARG_NAME}): Abhaengigkeit '${dep}' ist noch nicht "
                "definiert. Module werden von unten nach oben eingebunden.")
        endif()
    endforeach()

    # ---- Ziel -------------------------------------------------------------
    set(target clib_${ARG_NAME})
    string(TOUPPER "${ARG_NAME}" upper)

    if(CLIB_BUILD_SHARED)
        add_library(${target} SHARED)
    else()
        add_library(${target} STATIC)
    endif()
    add_library(clib::${ARG_NAME} ALIAS ${target})

    target_sources(${target} PRIVATE ${ARG_SOURCES} ${ARG_LEGACY_SOURCES})
    clib_target_defaults(${target})

    if(ARG_LEGACY_SOURCES)
        if(MSVC)
            set_source_files_properties(${ARG_LEGACY_SOURCES} PROPERTIES COMPILE_OPTIONS "/WX-")
        else()
            set_source_files_properties(${ARG_LEGACY_SOURCES} PROPERTIES COMPILE_OPTIONS "-Wno-error")
        endif()
    endif()

    string(REPLACE "." ";" _parts "${ARG_VERSION}")
    list(GET _parts 0 major)
    list(GET _parts 1 minor)
    list(GET _parts 2 patch)

    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME clib_${ARG_NAME}
        EXPORT_NAME ${ARG_NAME}
        VERSION ${ARG_VERSION}
        SOVERSION ${major}
        C_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
        CLIB_MODULE_VERSION ${ARG_VERSION})

    # Export-Steuerung: clib/<modul>_export.h wertet diese Makros aus.
    target_compile_definitions(${target} PRIVATE CLIB_BUILDING_${upper})
    if(CLIB_BUILD_SHARED)
        target_compile_definitions(${target} PUBLIC CLIB_SHARED)
    endif()

    # ---- Versions-Header --------------------------------------------------
    set(gen_include "${CMAKE_CURRENT_BINARY_DIR}/include")
    set(CLIB_MODULE_NAME  "${ARG_NAME}")
    set(CLIB_MODULE_UPPER "${upper}")
    set(CLIB_MODULE_MAJOR "${major}")
    set(CLIB_MODULE_MINOR "${minor}")
    set(CLIB_MODULE_PATCH "${patch}")
    set(CLIB_MODULE_VERSION "${ARG_VERSION}")
    configure_file("${_CLIB_VERSION_TEMPLATE}"
        "${gen_include}/clib/${ARG_NAME}_version.h" @ONLY)
    configure_file("${_CLIB_EXPORT_TEMPLATE}"
        "${gen_include}/clib/${ARG_NAME}_export.h" @ONLY)

    target_include_directories(${target}
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<BUILD_INTERFACE:${gen_include}>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src)

    # ---- Abhaengigkeiten --------------------------------------------------
    foreach(dep IN LISTS ARG_DEPENDS)
        target_link_libraries(${target} PUBLIC clib::${dep})
    endforeach()
    foreach(lib IN LISTS ARG_SYSTEM_LIBS)
        if(lib STREQUAL "m" AND WIN32)
            continue()  # Mathematikfunktionen stecken unter Windows in der C-Laufzeit
        endif()
        target_link_libraries(${target} PUBLIC ${lib})
    endforeach()

    set_property(GLOBAL APPEND PROPERTY CLIB_LIBRARIES ${ARG_NAME})
    set_property(GLOBAL PROPERTY CLIB_DEPENDS_${ARG_NAME} "${ARG_DEPENDS}")

    # ---- Tests und Beispiele ----------------------------------------------
    if(CLIB_BUILD_TESTS)
        foreach(test_src IN LISTS ARG_TESTS)
            get_filename_component(test_base "${test_src}" NAME_WE)
            get_filename_component(test_dir  "${test_src}" DIRECTORY)
            get_filename_component(test_kind "${test_dir}" NAME)
            if(test_kind STREQUAL "characterization")
                set(label "legacy")
            elseif(test_kind STREQUAL "unit" OR test_kind STREQUAL "")
                set(label "unit")
            else()
                set(label "${test_kind}")
            endif()
            clib_add_test(NAME ${ARG_NAME}.${test_base}
                SOURCES ${test_src}
                LIBRARIES ${target}
                LABELS ${label} ${ARG_NAME})
        endforeach()
    endif()
    foreach(example_src IN LISTS ARG_EXAMPLES)
        get_filename_component(example_base "${example_src}" NAME_WE)
        clib_add_example(NAME ${ARG_NAME}.${example_base}
            SOURCES ${example_src} LIBRARIES ${target})
    endforeach()

    # ---- Installation -----------------------------------------------------
    if(NOT ARG_NO_INSTALL)
        install(TARGETS ${target}
            EXPORT clibTargets
            ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
            LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
            INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/include")
            install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/"
                DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
        endif()
        install(FILES
                "${gen_include}/clib/${ARG_NAME}_version.h"
                "${gen_include}/clib/${ARG_NAME}_export.h"
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/clib)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/library.json")
            install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/library.json"
                DESTINATION ${CMAKE_INSTALL_DATADIR}/clib/libs/${ARG_NAME})
        endif()
        set_property(GLOBAL APPEND PROPERTY CLIB_INSTALLED_LIBRARIES ${ARG_NAME})
    endif()
endfunction()
