# Installation und Paketdateien fuer find_package(clib).
include_guard(GLOBAL)

include(CMakePackageConfigHelpers)

set(_CLIB_CONFIG_TEMPLATE "${CMAKE_CURRENT_LIST_DIR}/clibConfig.cmake.in")

function(clib_install_package)
    set(config_dir "${CMAKE_INSTALL_LIBDIR}/cmake/clib")
    get_property(installed GLOBAL PROPERTY CLIB_INSTALLED_LIBRARIES)

    # Ohne installierte Bibliothek gibt es kein Export-Set (Stand AP 1).
    if(installed)
        install(EXPORT clibTargets
            NAMESPACE clib::
            FILE clibTargets.cmake
            DESTINATION ${config_dir})
    endif()

    set(CLIB_PACKAGE_COMPONENTS "${installed}")
    configure_package_config_file("${_CLIB_CONFIG_TEMPLATE}"
        "${PROJECT_BINARY_DIR}/clibConfig.cmake"
        INSTALL_DESTINATION ${config_dir})
    write_basic_package_version_file("${PROJECT_BINARY_DIR}/clibConfigVersion.cmake"
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion)

    install(FILES
        "${PROJECT_BINARY_DIR}/clibConfig.cmake"
        "${PROJECT_BINARY_DIR}/clibConfigVersion.cmake"
        DESTINATION ${config_dir})
endfunction()

function(clib_print_summary)
    get_property(libs GLOBAL PROPERTY CLIB_LIBRARIES)
    if(NOT libs)
        set(libs "(keine)")
    endif()
    message(STATUS "clib ${PROJECT_VERSION}")
    message(STATUS "  Compiler:      ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}")
    message(STATUS "  Bibliotheken:  ${libs}")
    message(STATUS "  Shared:        ${CLIB_BUILD_SHARED}")
    message(STATUS "  Tests:         ${CLIB_BUILD_TESTS} (Selbsttest: ${CLIB_BUILD_SELFTEST})")
    message(STATUS "  Warnungen=Fehler: ${CLIB_WARNINGS_AS_ERRORS}")
    message(STATUS "  Sanitizer:     ${CLIB_SANITIZERS}  Abdeckung: ${CLIB_COVERAGE}")
endfunction()
