# Hilfsfunktionen fuer Tests und Beispiele.
include_guard(GLOBAL)

# clib_add_test(NAME <name> SOURCES <dateien...>
#               [LIBRARIES <ziele...>] [LABELS <labels...>] [WILL_FAIL])
#
# Baut ein Testprogramm mit dem clib-Testframework und registriert es bei CTest.
# Testname in CTest: <name>. WILL_FAIL kehrt das erwartete Ergebnis um
# (fuer Selbsttests, die einen Fehlschlag nachweisen sollen).
function(clib_add_test)
    cmake_parse_arguments(PARSE_ARGV 0 ARG "WILL_FAIL" "NAME" "SOURCES;LIBRARIES;LABELS")
    if(NOT ARG_NAME OR NOT ARG_SOURCES)
        message(FATAL_ERROR "clib_add_test: NAME und SOURCES sind Pflicht.")
    endif()

    string(REPLACE "." "_" _exe "test_${ARG_NAME}")
    add_executable(${_exe} ${ARG_SOURCES})
    clib_target_defaults(${_exe})
    target_link_libraries(${_exe} PRIVATE clib_test_framework ${ARG_LIBRARIES})

    add_test(NAME ${ARG_NAME} COMMAND ${_exe})
    set_tests_properties(${ARG_NAME} PROPERTIES TIMEOUT 120)
    if(ARG_LABELS)
        set_tests_properties(${ARG_NAME} PROPERTIES LABELS "${ARG_LABELS}")
    endif()
    if(ARG_WILL_FAIL)
        set_tests_properties(${ARG_NAME} PROPERTIES WILL_FAIL TRUE)
    endif()
endfunction()

# clib_add_example(NAME <name> SOURCES <dateien...> [LIBRARIES <ziele...>])
#
# Baut ein Beispielprogramm. Mit CLIB_BUILD_TESTS laeuft es zusaetzlich als
# Test (Label "example"); erwartet wird Exit-Code 0.
function(clib_add_example)
    cmake_parse_arguments(PARSE_ARGV 0 ARG "" "NAME" "SOURCES;LIBRARIES")
    if(NOT CLIB_BUILD_EXAMPLES)
        return()
    endif()
    string(REPLACE "." "_" _exe "example_${ARG_NAME}")
    add_executable(${_exe} ${ARG_SOURCES})
    clib_target_defaults(${_exe})
    target_link_libraries(${_exe} PRIVATE ${ARG_LIBRARIES})
    if(CLIB_BUILD_TESTS)
        add_test(NAME example.${ARG_NAME} COMMAND ${_exe})
        set_tests_properties(example.${ARG_NAME} PROPERTIES LABELS "example" TIMEOUT 60)
    endif()
endfunction()
