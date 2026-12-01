# Testbibliothek "selftest": gleicher Aufbau wie eine echte clib-Bibliothek.
clib_add_library(
    NAME     selftest
    VERSION  0.1.2
    SOURCES  src/selftest.c
    TESTS    tests/unit/test_selftest.c
    EXAMPLES examples/selftest_demo.c)
