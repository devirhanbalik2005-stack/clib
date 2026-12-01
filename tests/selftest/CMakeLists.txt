# Selbsttest des Build-Systems (nur mit CLIB_BUILD_SELFTEST=ON).
#
# "selftest" ist keine clib-Bibliothek, sondern prueft clib_add_library:
# Ziel und Alias, Versions-Header, Export bei Shared-Builds, Tests,
# Beispiele, Installation und find_package(clib COMPONENTS selftest).
# Die Bibliothek wird in echten Installationen nie mitgebaut (Option OFF).

add_subdirectory(lib)

# Installation in einen Testordner und ein separates Verbraucherprojekt, das
# die Bibliothek per find_package findet, baut und ausfuehrt.
set(_extra_flags "")
if(CLIB_SANITIZERS AND NOT MSVC AND NOT WIN32)
    set(_extra_flags "-fsanitize=address,undefined")
endif()
if(CLIB_COVERAGE AND NOT MSVC)
    set(_extra_flags "${_extra_flags} --coverage")
endif()

add_test(NAME selftest.install_and_find_package
    COMMAND ${CMAKE_COMMAND}
        -DBUILD_DIR=${PROJECT_BINARY_DIR}
        -DPREFIX=${CMAKE_CURRENT_BINARY_DIR}/install-test
        -DCONSUMER_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/consumer
        -DCONSUMER_BINARY=${CMAKE_CURRENT_BINARY_DIR}/consumer-build
        -DCONFIG=$<CONFIG>
        -DGENERATOR=${CMAKE_GENERATOR}
        -DGENERATOR_PLATFORM=${CMAKE_GENERATOR_PLATFORM}
        -DC_COMPILER=${CMAKE_C_COMPILER}
        -DEXTRA_C_FLAGS=${_extra_flags}
        -DCTEST=${CMAKE_CTEST_COMMAND}
        -P ${PROJECT_SOURCE_DIR}/cmake/ClibInstallTest.cmake)
set_tests_properties(selftest.install_and_find_package PROPERTIES
    LABELS "cmake;integration"
    TIMEOUT 300
    # Installiert in denselben Testordner wie andere Laeufe: nicht parallel.
    RUN_SERIAL TRUE)
