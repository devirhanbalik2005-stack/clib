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
# Installationsregeln, CTest-Eintraege. Mit clib_meta (CLIB_BUILD_TOOLS) wird
# libs/<modul>/library.json bei jedem Build geprueft; eine Abweichung bricht
# den Build ab (siehe clib_meta_attach weiter unten).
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

    # ---- Metadaten (library.json) -------------------------------------------
    # CTest-Namen, die diese Bibliothek deklariert (Schema v3: "tests"). Sie
    # gelten unabhaengig von CLIB_BUILD_TESTS/EXAMPLES, damit die Pruefung in
    # jeder Konfiguration gleich ausfaellt.
    set(declared_tests meta.${ARG_NAME}.check meta.${ARG_NAME}.signatures)
    foreach(test_src IN LISTS ARG_TESTS)
        get_filename_component(test_base "${test_src}" NAME_WE)
        list(APPEND declared_tests ${ARG_NAME}.${test_base})
    endforeach()
    foreach(example_src IN LISTS ARG_EXAMPLES)
        get_filename_component(example_base "${example_src}" NAME_WE)
        list(APPEND declared_tests example.${ARG_NAME}.${example_base})
    endforeach()

    _clib_meta_attach(
        NAME ${ARG_NAME}
        VERSION ${ARG_VERSION}
        TARGET ${target}
        SOURCES ${ARG_SOURCES} ${ARG_LEGACY_SOURCES}
        DEPENDS ${ARG_DEPENDS}
        EXAMPLES ${ARG_EXAMPLES}
        TESTS ${declared_tests}
        RAW_ALLOCATION_ALLOWED ${ARG_RAW_ALLOCATION_ALLOWED})
endfunction()

# Haengt die Metadatenpruefung an eine Bibliothek (intern, von clib_add_library).
#
# 1. Beim Build: "clib_meta check" vergleicht library.json mit Headern, Quellen,
#    Beispielen und DEPENDS, prueft Includes und direkte malloc/free-Aufrufe.
# 2. Beim Build: "clib_meta gen-check" erzeugt meta_check_<modul>.c; der Compiler
#    prueft darin jede Signatur, jeden Enum-Wert und jedes Strukturfeld, der
#    Linker jede Implementierung. Beides ist Teil von ALL: eine Abweichung
#    bricht den Build ab.
# 3. In CTest (Label "meta"): beide Pruefungen noch einmal als Test.
function(_clib_meta_attach)
    cmake_parse_arguments(PARSE_ARGV 0 ARG "" "NAME;VERSION;TARGET"
        "SOURCES;DEPENDS;EXAMPLES;TESTS;RAW_ALLOCATION_ALLOWED")
    set(json "${CMAKE_CURRENT_SOURCE_DIR}/library.json")

    if(NOT EXISTS "${json}")
        if(ARG_NAME STREQUAL "selftest")
            return() # Testbibliothek des Build-Systems hat keine Metadaten
        endif()
        message(FATAL_ERROR
            "clib_add_library(${ARG_NAME}): library.json fehlt. Jede Bibliothek "
            "beschreibt sich selbst (docs/METADATA.md).")
    endif()

    file(RELATIVE_PATH source_dir "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}")
    set_property(GLOBAL PROPERTY CLIB_JSON_${ARG_NAME} "${json}")
    set_property(GLOBAL PROPERTY CLIB_SOURCE_DIR_${ARG_NAME} "${source_dir}")
    set_property(GLOBAL APPEND PROPERTY CLIB_META_LIBRARIES ${ARG_NAME})

    if(NOT TARGET clib_meta)
        message(STATUS "clib: Metadatenpruefung fuer ${ARG_NAME} uebersprungen (CLIB_BUILD_TOOLS=OFF)")
        return()
    endif()

    # Dateilisten relativ zum Bibliotheksordner
    file(GLOB_RECURSE public_headers RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
        CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")
    file(GLOB_RECURSE scan_files RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
        CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
    list(SORT public_headers)
    list(SORT scan_files)

    set(args check
        --library "${json}"
        --root "${CMAKE_CURRENT_SOURCE_DIR}"
        --categories "${PROJECT_SOURCE_DIR}/schemas/categories.json"
        --name ${ARG_NAME}
        --version ${ARG_VERSION})
    set(depends_files "${json}" "${PROJECT_SOURCE_DIR}/schemas/categories.json")
    if(NOT ARG_NAME STREQUAL "core")
        get_property(core_json GLOBAL PROPERTY CLIB_JSON_core)
        if(NOT core_json)
            message(FATAL_ERROR "clib_add_library(${ARG_NAME}): core muss vor allen anderen Bibliotheken eingebunden sein.")
        endif()
        list(APPEND args --core "${core_json}")
        list(APPEND depends_files "${core_json}")
    endif()
    foreach(dep IN LISTS ARG_DEPENDS)
        get_property(dep_json GLOBAL PROPERTY CLIB_JSON_${dep})
        list(APPEND args --depend ${dep})
        if(dep_json)
            list(APPEND args --with "${dep_json}")
            list(APPEND depends_files "${dep_json}")
        endif()
    endforeach()
    foreach(item IN LISTS ARG_SOURCES)
        file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/${item}")
        list(APPEND args --source "${rel}")
    endforeach()
    foreach(item IN LISTS ARG_EXAMPLES)
        list(APPEND args --example "${item}")
    endforeach()
    foreach(item IN LISTS public_headers)
        list(APPEND args --public-header "${item}")
        list(APPEND depends_files "${CMAKE_CURRENT_SOURCE_DIR}/${item}")
    endforeach()
    foreach(item IN LISTS scan_files)
        list(APPEND args --scan "${item}")
        list(APPEND depends_files "${CMAKE_CURRENT_SOURCE_DIR}/${item}")
    endforeach()
    foreach(item IN LISTS ARG_RAW_ALLOCATION_ALLOWED)
        list(APPEND args --allow-raw-alloc "${item}")
    endforeach()
    foreach(item IN LISTS ARG_TESTS)
        list(APPEND args --test "${item}")
    endforeach()
    if(EXISTS "${PROJECT_SOURCE_DIR}/docs/TECH_DEBT.md")
        list(APPEND args --tech-debt "${PROJECT_SOURCE_DIR}/docs/TECH_DEBT.md")
        list(APPEND depends_files "${PROJECT_SOURCE_DIR}/docs/TECH_DEBT.md")
    endif()
    list(REMOVE_DUPLICATES depends_files)

    set(meta_dir "${CMAKE_CURRENT_BINARY_DIR}/meta")
    set(stamp "${meta_dir}/${ARG_NAME}.check.stamp")
    set(generated "${meta_dir}/meta_check_${ARG_NAME}.c")

    add_custom_command(OUTPUT "${stamp}"
        COMMAND clib_meta ${args}
        COMMAND ${CMAKE_COMMAND} -E touch "${stamp}"
        DEPENDS clib_meta ${depends_files}
        COMMENT "clib_meta: pruefe library.json von ${ARG_NAME}"
        VERBATIM)
    add_custom_command(OUTPUT "${generated}"
        COMMAND clib_meta gen-check --library "${json}" --output "${generated}"
        DEPENDS clib_meta "${json}" "${stamp}"
        COMMENT "clib_meta: erzeuge Compiler-Pruefung fuer ${ARG_NAME}"
        VERBATIM)

    add_executable(meta_check_${ARG_NAME} "${generated}")
    target_link_libraries(meta_check_${ARG_NAME} PRIVATE ${ARG_TARGET})
    clib_target_defaults(meta_check_${ARG_NAME})

    if(CLIB_BUILD_TESTS)
        add_test(NAME meta.${ARG_NAME}.check COMMAND clib_meta ${args})
        add_test(NAME meta.${ARG_NAME}.signatures COMMAND meta_check_${ARG_NAME})
        set_tests_properties(meta.${ARG_NAME}.check meta.${ARG_NAME}.signatures
            PROPERTIES LABELS "meta;${ARG_NAME}")
    endif()
endfunction()

# Erzeugt share/clib/registry/clib_registry.json (Schema v2) und die
# Registries im bisherigen Proxy-Format v1 aus allen library.json.
function(clib_add_registry)
    get_property(libs GLOBAL PROPERTY CLIB_META_LIBRARIES)
    if(NOT libs OR NOT TARGET clib_meta)
        return()
    endif()
    set(out_dir "${PROJECT_BINARY_DIR}/share/clib/registry")
    set(registry "${out_dir}/clib_registry.json")
    set(args registry --output "${registry}" --v1-dir "${out_dir}/v1"
        --clib-version ${PROJECT_VERSION})
    set(depends_files "")
    set(v1_files "")
    foreach(lib IN LISTS libs)
        get_property(json GLOBAL PROPERTY CLIB_JSON_${lib})
        get_property(dir GLOBAL PROPERTY CLIB_SOURCE_DIR_${lib})
        list(APPEND args --library "${json}" "${dir}")
        list(APPEND depends_files "${json}")
        list(APPEND v1_files "${out_dir}/v1/${lib}_registry.json")
        if(TARGET meta_check_${lib})
            list(APPEND depends_files meta_check_${lib}) # erst nach bestandener Pruefung
        endif()
    endforeach()

    add_custom_command(OUTPUT "${registry}" ${v1_files}
        COMMAND ${CMAKE_COMMAND} -E make_directory "${out_dir}/v1"
        COMMAND clib_meta ${args}
        DEPENDS clib_meta ${depends_files}
        COMMENT "clib_meta: erzeuge clib_registry.json"
        VERBATIM)
    add_custom_target(clib_registry ALL DEPENDS "${registry}" ${v1_files})

    install(FILES "${registry}" DESTINATION ${CMAKE_INSTALL_DATADIR}/clib/registry)
    install(FILES ${v1_files} DESTINATION ${CMAKE_INSTALL_DATADIR}/clib/registry/v1)

    if(CLIB_BUILD_TESTS)
        add_test(NAME meta.registry
            COMMAND clib_meta ${args})
        set_tests_properties(meta.registry PROPERTIES
            LABELS meta
            PASS_REGULAR_EXPRESSION "[1-9][0-9]* Bibliotheken, [1-9][0-9]* Funktionen")
    endif()
endfunction()
