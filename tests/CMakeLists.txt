# ---- Testframework --------------------------------------------------------
add_library(clib_test_framework STATIC
    framework/clib_test.c
    framework/clib_test_alloc.c)
target_include_directories(clib_test_framework PUBLIC framework)
clib_target_defaults(clib_test_framework)
if(NOT WIN32)
    target_link_libraries(clib_test_framework PUBLIC m)
endif()

# ---- Selbsttests des Testframeworks ----------------------------------------
clib_add_test(NAME framework.assertions
    SOURCES framework/selftest/test_assertions.c
    LABELS framework)

clib_add_test(NAME framework.allocator
    SOURCES framework/selftest/test_allocator.c
    LABELS framework)

# Muss scheitern: ein fehlschlagender Test fuehrt zu Exit-Code != 0.
clib_add_test(NAME framework.failure_is_reported
    SOURCES framework/selftest/test_failure.c
    LABELS framework
    WILL_FAIL)

# --list gibt die Testnamen aus.
add_test(NAME framework.list COMMAND test_framework_assertions --list)
set_tests_properties(framework.list PROPERTIES
    LABELS framework
    PASS_REGULAR_EXPRESSION "expect_int_passes")

# Ein Filter ohne Treffer ergibt Exit-Code 2 (kein stiller Erfolg).
add_test(NAME framework.empty_selection
    COMMAND test_framework_assertions gibt_es_nicht)
set_tests_properties(framework.empty_selection PROPERTIES
    LABELS framework
    WILL_FAIL TRUE)

# ---- Referenzstand ---------------------------------------------------------
add_test(NAME reference.checksums
    COMMAND ${CMAKE_COMMAND}
        -DCHECK_DIR=${PROJECT_SOURCE_DIR}/reference/bibliothek-c
        -P ${PROJECT_SOURCE_DIR}/cmake/ClibVerifyChecksums.cmake)
set_tests_properties(reference.checksums PROPERTIES LABELS reference)

# ---- Regeln von clib_add_library -------------------------------------------
# Jeder Fall konfiguriert ein Mini-Projekt, das gegen eine Regel verstoesst;
# der Test besteht nur, wenn CMake mit der erwarteten Meldung abbricht.
# Die Muster erlauben Zeilenumbrueche, weil CMake lange Meldungen umbricht.
foreach(rule_case
        dependency_forbidden "nicht[ \n]+erlaubt"
        dependency_order     "noch[ \n]+nicht[ \n]+definiert"
        unknown_module       "Architekturplan[ \n]+vorgesehen"
        selftest_guard       "CLIB_BUILD_SELFTEST=ON")
    if(NOT DEFINED _rule_name)
        set(_rule_name "${rule_case}")
        continue()
    endif()
    add_test(NAME cmake_rules.${_rule_name}
        COMMAND ${CMAKE_COMMAND}
            -S ${CMAKE_CURRENT_SOURCE_DIR}/cmake_rules/${_rule_name}
            -B ${CMAKE_CURRENT_BINARY_DIR}/cmake_rules/${_rule_name}
            -DCLIB_CMAKE_DIR=${PROJECT_SOURCE_DIR}/cmake)
    set_tests_properties(cmake_rules.${_rule_name} PROPERTIES
        LABELS cmake
        PASS_REGULAR_EXPRESSION "${rule_case}")
    unset(_rule_name)
endforeach()

# ---- Selbsttest des Build-Systems -------------------------------------------
if(CLIB_BUILD_SELFTEST)
    add_subdirectory(selftest)
endif()
