# Optionen des clib-Builds. Alle Optionen beginnen mit CLIB_.
include_guard(GLOBAL)

option(CLIB_BUILD_SHARED        "Bibliotheken als Shared Library (DLL/.so/.dylib) bauen" OFF)
option(CLIB_BUILD_TESTS         "Tests bauen und bei CTest registrieren" ${PROJECT_IS_TOP_LEVEL})
option(CLIB_BUILD_EXAMPLES      "Beispielprogramme bauen (und als Test ausfuehren)" ${PROJECT_IS_TOP_LEVEL})
option(CLIB_BUILD_TOOLS         "Werkzeuge bauen (clib_meta: Metadatenpruefung und Registry)" ${PROJECT_IS_TOP_LEVEL})
option(CLIB_BUILD_SELFTEST      "Selbsttest des Build-Systems mit Testbibliothek" OFF)
option(CLIB_LEGACY_API          "Bisherige Funktionsnamen bereitstellen" ON)
option(CLIB_WARNINGS_AS_ERRORS  "Compiler-Warnungen als Fehler behandeln" OFF)
option(CLIB_SANITIZERS          "AddressSanitizer und UndefinedBehaviorSanitizer (GCC/Clang)" OFF)
option(CLIB_COVERAGE            "Abdeckungsmessung mit gcov (GCC/Clang)" OFF)
option(CLIB_ALLOCATOR_TRACKING  "core zaehlt offene Bloecke des Standard-Allokators (Test/Debug, nicht thread-sicher)" OFF)

# Bekannte Module in Abhaengigkeitsreihenfolge (unten zuerst).
set(CLIB_KNOWN_MODULES core memory array sort statistics data_structures database
    CACHE INTERNAL "Alle clib-Module in Abhaengigkeitsreihenfolge")

foreach(_clib_module IN LISTS CLIB_KNOWN_MODULES)
    if(_clib_module STREQUAL "core")
        continue()  # core wird immer gebaut, sobald es existiert
    endif()
    option(CLIB_WITH_${_clib_module} "Bibliothek ${_clib_module} bauen" ON)
endforeach()
unset(_clib_module)

if(CLIB_SANITIZERS AND MSVC)
    message(WARNING "CLIB_SANITIZERS wird mit MSVC nicht unterstuetzt und ignoriert.")
endif()
if(CLIB_COVERAGE AND MSVC)
    message(WARNING "CLIB_COVERAGE wird mit MSVC nicht unterstuetzt und ignoriert.")
endif()

# Unter MinGW printf-Formate wie %zu und %lld standardkonform behandeln.
if(MINGW)
    add_compile_definitions(__USE_MINGW_ANSI_STDIO=1)
endif()
