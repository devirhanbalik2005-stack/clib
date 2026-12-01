# Prueft einen Ordner gegen seine Datei SHA256SUMS (Format von sha256sum).
#
#   cmake -DCHECK_DIR=<ordner> -P ClibVerifyChecksums.cmake
#
# Fehler, wenn eine Datei fehlt, sich geaendert hat oder eine Datei im Ordner
# liegt, die nicht in SHA256SUMS steht. Nur CMake, keine weiteren Werkzeuge.

cmake_minimum_required(VERSION 3.25)

if(NOT CHECK_DIR OR NOT IS_DIRECTORY "${CHECK_DIR}")
    message(FATAL_ERROR "CHECK_DIR fehlt oder ist kein Ordner: '${CHECK_DIR}'")
endif()

set(sums_file "${CHECK_DIR}/SHA256SUMS")
if(NOT EXISTS "${sums_file}")
    message(FATAL_ERROR "SHA256SUMS fehlt in ${CHECK_DIR}")
endif()

file(STRINGS "${sums_file}" lines)
set(listed "SHA256SUMS")
set(errors 0)
set(checked 0)

foreach(line IN LISTS lines)
    if(line STREQUAL "")
        continue()
    endif()
    if(NOT line MATCHES "^([0-9a-f]+) [ *](.+)$")
        message(SEND_ERROR "Ungueltige Zeile in SHA256SUMS: ${line}")
        math(EXPR errors "${errors} + 1")
        continue()
    endif()
    set(expected "${CMAKE_MATCH_1}")
    set(name "${CMAKE_MATCH_2}")
    list(APPEND listed "${name}")

    if(NOT EXISTS "${CHECK_DIR}/${name}")
        message(SEND_ERROR "FEHLT:     ${name}")
        math(EXPR errors "${errors} + 1")
        continue()
    endif()
    file(SHA256 "${CHECK_DIR}/${name}" actual)
    if(NOT actual STREQUAL expected)
        message(SEND_ERROR "GEAENDERT: ${name}\n  erwartet ${expected}\n  ist      ${actual}")
        math(EXPR errors "${errors} + 1")
    else()
        message(STATUS "OK:        ${name}")
    endif()
    math(EXPR checked "${checked} + 1")
endforeach()

file(GLOB present RELATIVE "${CHECK_DIR}" "${CHECK_DIR}/*")
foreach(name IN LISTS present)
    if(NOT name IN_LIST listed)
        message(SEND_ERROR "ZUSAETZLICH: ${name} (nicht in SHA256SUMS)")
        math(EXPR errors "${errors} + 1")
    endif()
endforeach()

if(errors GREATER 0)
    message(FATAL_ERROR "Referenzstand verletzt: ${errors} Abweichung(en).")
endif()
message(STATUS "Referenzstand unveraendert: ${checked} Dateien geprueft.")
