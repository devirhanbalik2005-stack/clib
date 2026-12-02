# Einheitliche Compiler-Einstellungen fuer alle clib-Ziele.
include_guard(GLOBAL)

# clib_target_defaults(<target> [LEGACY])
#
# Setzt C11 ohne Erweiterungen, Warnprofil, Sanitizer und Abdeckung.
# LEGACY: Bestandscode. Das volle Warnprofil bleibt aktiv, aber Warnungen
# werden auch bei CLIB_WARNINGS_AS_ERRORS nicht zu Fehlern. Die Ausnahmen
# werden pro Bibliothek in docs/TECH_DEBT.md gefuehrt und abgebaut.
function(clib_target_defaults target)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "LEGACY" "" "")

    set_target_properties(${target} PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF)

    if(MSVC)
        # /Zc:preprocessor: standardkonformer Praeprozessor (__VA_ARGS__).
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8 /Zc:preprocessor)
        # MSVC stuft Standardfunktionen wie fopen als "unsicher" ein (C4996) und
        # empfiehlt nicht portable _s-Varianten. clib bleibt bei Standard-C.
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
        if(CLIB_WARNINGS_AS_ERRORS AND NOT ARG_LEGACY)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic
            -Wconversion -Wsign-conversion -Wshadow
            -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual
            -Wformat=2 -Wundef)
        if(CLIB_WARNINGS_AS_ERRORS AND NOT ARG_LEGACY)
            target_compile_options(${target} PRIVATE -Werror)
        endif()

        if(CLIB_SANITIZERS AND NOT WIN32)
            target_compile_options(${target} PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endif()

        if(CLIB_COVERAGE)
            target_compile_options(${target} PRIVATE --coverage -O0 -g)
            target_link_options(${target} PRIVATE --coverage)
        endif()
    endif()
endfunction()
