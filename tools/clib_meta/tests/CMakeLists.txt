# Tests fuer clib_meta: Bausteine (Unit), angenommene und abgelehnte Metadaten,
# Compiler-Pruefung (gen-check), Registry und skeleton.

set(FIX "${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
set(CORE_JSON "${PROJECT_SOURCE_DIR}/libs/core/library.json")
set(CATEGORIES "${PROJECT_SOURCE_DIR}/schemas/categories.json")
set(OUT "${CMAKE_CURRENT_BINARY_DIR}/out")
file(MAKE_DIRECTORY "${OUT}" "${OUT}/v1_from_v2" "${OUT}/v1_from_v3")

# ---- Unit-Tests der Bausteine ----------------------------------------------
foreach(unit json cscan registry)
    clib_add_test(NAME meta_tool.unit.${unit}
        SOURCES unit/test_${unit}.c
        LIBRARIES clib_meta_core
        LABELS meta unit)
    target_compile_definitions(test_meta_tool_unit_${unit} PRIVATE
        "META_TEST_FIXTURES=\"${FIX}\""
        "META_TEST_CORE_JSON=\"${CORE_JSON}\""
        "META_TEST_OUT=\"${OUT}\"")
endforeach()

# ---- check: Grundaufruf fuer die Testbibliothek ------------------------------
set(META_FIXTURE_ARGS
    --root "${FIX}/good"
    --categories "${CATEGORIES}"
    --core "${CORE_JSON}"
    --with "${CORE_JSON}"
    --name fixture --version 1.2.3
    --api-macro CLIB_FIXTURE_API
    --depend core
    --source src/fixture.c
    --example examples/demo.c
    --public-header include/clib/fixture.h
    --scan include/clib/fixture.h
    --scan src/fixture.c)
# Schema v3: bekannte CTest-Namen und TECH_DEBT.md der Testbibliothek
set(META_FIXTURE_V3_ARGS
    --test example.fixture.demo
    --test meta.fixture.check
    --tech-debt "${FIX}/TECH_DEBT.md")

# meta_case(<name> <library.json> <erwartetes Muster> [weitere Argumente...])
function(meta_case name json pattern)
    add_test(NAME meta_tool.${name}
        COMMAND clib_meta check --library "${json}" ${META_FIXTURE_ARGS} ${META_FIXTURE_V3_ARGS} ${ARGN})
    set_tests_properties(meta_tool.${name} PROPERTIES
        LABELS meta
        PASS_REGULAR_EXPRESSION "${pattern}")
endfunction()

meta_case(accept.good "${FIX}/good/library.json" "fixture: 3 Funktionen, 2 Typen, 0 Fehler")

foreach(rule
        missing_in_json       META-MISSING-IN-JSON
        missing_in_header     META-MISSING-IN-HEADER
        param_name            META-SIGNATURE
        param_type            META-SIGNATURE
        return_type           META-SIGNATURE
        broken_signature      META-SIGNATURE
        unknown_errcode       META-ERRCODE
        bad_category          META-CATEGORY
        depends_mismatch      META-DEPENDS
        missing_example       META-EXAMPLE
        bad_reference         META-REF
        version_mismatch      META-VERSION
        bad_prefix            META-NAME
        missing_field         META-SCHEMA
        bad_direction         META-SCHEMA
        duplicate_function    META-DUP
        invalid_json          META-JSON)
    if(NOT DEFINED _case)
        set(_case "${rule}")
        continue()
    endif()
    meta_case(reject.${_case} "${FIX}/cases/${_case}.json" "\\[${rule}\\]")
    unset(_case)
endforeach()

# ---- Schema v3 (platforms, tests, known_issues) ------------------------------------
meta_case(accept.v3_good "${FIX}/cases/v3_good.json" "fixture: 3 Funktionen, 2 Typen, 0 Fehler")
foreach(rule
        v3_unknown_test        "\\[META-TEST\\].*fixture.test_gibt_es_nicht"
        v3_unknown_issue       "\\[META-ISSUE\\].*TD-99"
        v3_bad_issue_id        "\\[META-ISSUE\\].*td5"
        v3_bad_platform        "\\[META-PLATFORM\\].*freebsd"
        v3_bad_platform_value  "\\[META-PLATFORM\\].*macos"
        v3_empty_platforms     "\\[META-PLATFORM\\]"
        v3_bad_severity        "\\[META-SCHEMA\\].*severity"
        v3_issue_extra_field   "\\[META-SCHEMA\\].*status"
        v3_empty_tests         "\\[META-SCHEMA\\].*tests"
        v3_fields_in_v2        "\\[META-SCHEMA\\].*erst ab"
        schema_version_4       "\\[META-SCHEMA\\].*schema_version")
    if(NOT DEFINED _case)
        set(_case "${rule}")
        continue()
    endif()
    meta_case(reject.${_case} "${FIX}/cases/${_case}.json" "${rule}")
    unset(_case)
endforeach()
# Ohne --tech-debt kann known_issues nicht geprueft werden: Fehler statt Annahme.
add_test(NAME meta_tool.reject.v3_issue_without_tech_debt
    COMMAND clib_meta check --library "${FIX}/cases/v3_good.json" ${META_FIXTURE_ARGS}
            --test example.fixture.demo --test meta.fixture.check)
set_tests_properties(meta_tool.reject.v3_issue_without_tech_debt PROPERTIES
    LABELS meta
    PASS_REGULAR_EXPRESSION "\\[META-ISSUE\\].*--tech-debt fehlt")
# Ohne --test sind genannte Tests unbekannt.
add_test(NAME meta_tool.reject.v3_tests_without_ctest_names
    COMMAND clib_meta check --library "${FIX}/cases/v3_good.json" ${META_FIXTURE_ARGS}
            --tech-debt "${FIX}/TECH_DEBT.md")
set_tests_properties(meta_tool.reject.v3_tests_without_ctest_names PROPERTIES
    LABELS meta
    PASS_REGULAR_EXPRESSION "\\[META-TEST\\]")

meta_case(reject.include_not_in_depends "${FIX}/good/library.json" "\\[META-INCLUDE\\]"
    --scan ../extra/bad_include.c)
meta_case(reject.raw_malloc "${FIX}/good/library.json"
    "raw_malloc.c:10: Fehler \\[META-ALLOC\\]: direkter Aufruf von malloc"
    --scan ../extra/raw_malloc.c)
# Kommentare und Zeichenketten zaehlen nicht ("free(x)" steht nur in einem Literal):
set_tests_properties(meta_tool.reject.raw_malloc PROPERTIES
    FAIL_REGULAR_EXPRESSION "Aufruf von free")
meta_case(reject.source_not_listed "${FIX}/good/library.json" "\\[META-SOURCES\\]"
    --source src/andere.c)
meta_case(reject.header_not_listed "${FIX}/good/library.json" "\\[META-HEADERS\\]"
    --public-header include/clib/fixture_unimplemented.h)

# ---- gen-check: der Compiler prueft Signaturen, Enum-Werte und Felder ----------
add_library(clib_meta_fixture STATIC "${FIX}/good/src/fixture.c")
target_include_directories(clib_meta_fixture PUBLIC "${FIX}/good/include")
target_link_libraries(clib_meta_fixture PUBLIC clib::core)
clib_target_defaults(clib_meta_fixture)

# meta_compile_case(<name> <library.json> [EXPECT_FAIL <muster>])
function(meta_compile_case name json)
    cmake_parse_arguments(PARSE_ARGV 2 ARG "" "EXPECT_FAIL" "")
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/meta_fixture_${name}.c")
    add_custom_command(OUTPUT "${generated}"
        COMMAND clib_meta gen-check --library "${json}" --output "${generated}"
        DEPENDS clib_meta "${json}"
        COMMENT "clib_meta: Pruefdatei fuer Testfall ${name}")
    add_executable(meta_fixture_${name} "${generated}")
    target_link_libraries(meta_fixture_${name} PRIVATE clib_meta_fixture)
    clib_target_defaults(meta_fixture_${name})
    if(ARG_EXPECT_FAIL)
        # Darf nicht im normalen Build mitlaufen: der Test baut es gezielt und
        # erwartet einen Compiler- bzw. Linkerfehler mit dieser Meldung.
        set_target_properties(meta_fixture_${name} PROPERTIES EXCLUDE_FROM_ALL TRUE)
        add_test(NAME meta_tool.compile.${name}
            COMMAND ${CMAKE_COMMAND} --build "${CMAKE_BINARY_DIR}"
                    --target meta_fixture_${name} --config $<CONFIG>)
        set_tests_properties(meta_tool.compile.${name} PROPERTIES
            LABELS meta
            PASS_REGULAR_EXPRESSION "${ARG_EXPECT_FAIL}"
            RUN_SERIAL TRUE)
    else()
        add_test(NAME meta_tool.compile.${name} COMMAND meta_fixture_${name})
        set_tests_properties(meta_tool.compile.${name} PROPERTIES
            LABELS meta
            PASS_REGULAR_EXPRESSION "3 Funktionen und 4 Typpruefungen bestaetigt")
    endif()
endfunction()

meta_compile_case(good "${FIX}/good/library.json")
meta_compile_case(compile_signature "${FIX}/cases/compile_signature.json"
    EXPECT_FAIL "Signatur von Fixture_Sum weicht von library.json ab")
meta_compile_case(compile_enum "${FIX}/cases/compile_enum.json"
    EXPECT_FAIL "FIXTURE_GREEN hat nicht den Wert 3")
meta_compile_case(compile_field "${FIX}/cases/compile_field.json"
    EXPECT_FAIL "Feld FixturePoint.y fehlt oder hat einen anderen Typ")
meta_compile_case(compile_missing_impl "${FIX}/cases/compile_missing_impl.json"
    EXPECT_FAIL "Fixture_Missing")

# ---- registry ----------------------------------------------------------------
add_test(NAME meta_tool.registry.accept
    COMMAND clib_meta registry
        --library "${CORE_JSON}" libs/core
        --library "${FIX}/good/library.json" tools/clib_meta/tests/fixtures/good
        --output "${OUT}/registry_accept.json"
        --v1-dir "${OUT}"
        --clib-version 9.9.9)
set_tests_properties(meta_tool.registry.accept PROPERTIES
    LABELS meta
    PASS_REGULAR_EXPRESSION "2 Bibliotheken, [0-9]+ Funktionen, 4 Typen")

add_test(NAME meta_tool.registry.reject_cycle
    COMMAND clib_meta registry
        --library "${FIX}/cases/cycle_a.json" a
        --library "${FIX}/cases/cycle_b.json" b
        --output "${OUT}/registry_cycle.json")
set_tests_properties(meta_tool.registry.reject_cycle PROPERTIES
    LABELS meta
    PASS_REGULAR_EXPRESSION "\\[META-CYCLE\\]")

add_test(NAME meta_tool.registry.reject_unknown_dependency
    COMMAND clib_meta registry
        --library "${FIX}/good/library.json" good
        --output "${OUT}/registry_unknown.json")
set_tests_properties(meta_tool.registry.reject_unknown_dependency PROPERTIES
    LABELS meta
    PASS_REGULAR_EXPRESSION "\\[META-DEPENDS\\]")

# ---- skeleton und Bedienung -----------------------------------------------------
add_test(NAME meta_tool.skeleton
    COMMAND clib_meta skeleton --header "${FIX}/good/include/clib/fixture.h"
        --api-macro CLIB_FIXTURE_API --header-name clib/fixture.h)
set_tests_properties(meta_tool.skeleton PROPERTIES
    LABELS meta
    PASS_REGULAR_EXPRESSION "\"description\": \"Addiert zwei Zahlen\\.\"")

add_test(NAME meta_tool.usage_error COMMAND clib_meta)
set_tests_properties(meta_tool.usage_error PROPERTIES LABELS meta WILL_FAIL TRUE)
