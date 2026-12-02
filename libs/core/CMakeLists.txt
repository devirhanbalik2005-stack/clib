# core: gemeinsame Grundlage aller clib-Bibliotheken. Keine Abhaengigkeiten.
clib_add_library(
    NAME     core
    VERSION  0.1.0
    SOURCES
        src/allocator.c
        src/checked.c
        src/status.c
        src/version.c
    TESTS
        tests/unit/test_allocator.c
        tests/unit/test_checked.c
        tests/unit/test_status.c
        tests/unit/test_version.c
    EXAMPLES
        examples/allocator_basics.c
        examples/status_and_checks.c
    RAW_ALLOCATION_ALLOWED
        src/allocator.c)

if(CLIB_ALLOCATOR_TRACKING)
    target_compile_definitions(clib_core PRIVATE CLIB_ALLOCATOR_TRACKING)
endif()
