# Installiert den Build in einen Testordner und baut ein Verbraucherprojekt,
# das clib per find_package findet. Aufruf durch den Test
# selftest.install_and_find_package (siehe tests/selftest/CMakeLists.txt).

cmake_minimum_required(VERSION 3.25)

foreach(var BUILD_DIR PREFIX CONSUMER_SOURCE CONSUMER_BINARY GENERATOR C_COMPILER CTEST)
    if(NOT ${var})
        message(FATAL_ERROR "ClibInstallTest: ${var} fehlt")
    endif()
endforeach()

# CONFIG ist leer, wenn ohne CMAKE_BUILD_TYPE gebaut wurde. Dann wird auch
# der Verbraucher ohne Build-Typ gebaut, damit die importierte Konfiguration passt.
set(config_args "")
set(build_type_args "")
set(ctest_args "")
if(CONFIG)
    set(config_args --config ${CONFIG})
    set(ctest_args -C ${CONFIG})
    set(build_type_args "-DCMAKE_BUILD_TYPE=${CONFIG}")
endif()

function(run_step title)
    message(STATUS "== ${title}")
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "Schritt fehlgeschlagen (${rc}): ${title}")
    endif()
endfunction()

file(REMOVE_RECURSE "${PREFIX}" "${CONSUMER_BINARY}")

run_step("Installation nach ${PREFIX}"
    ${CMAKE_COMMAND} --install "${BUILD_DIR}" --prefix "${PREFIX}" ${config_args})

set(configure_args
    -S "${CONSUMER_SOURCE}" -B "${CONSUMER_BINARY}"
    -G "${GENERATOR}"
    "-DCMAKE_PREFIX_PATH=${PREFIX}"
    ${build_type_args})
if(GENERATOR_PLATFORM)
    list(APPEND configure_args -A "${GENERATOR_PLATFORM}")
endif()
if(NOT GENERATOR MATCHES "Visual Studio")
    list(APPEND configure_args "-DCMAKE_C_COMPILER=${C_COMPILER}")
endif()
if(EXTRA_C_FLAGS)
    list(APPEND configure_args
        "-DCMAKE_C_FLAGS=${EXTRA_C_FLAGS}"
        "-DCMAKE_EXE_LINKER_FLAGS=${EXTRA_C_FLAGS}")
endif()

run_step("Verbraucher konfigurieren" ${CMAKE_COMMAND} ${configure_args})
run_step("Verbraucher bauen" ${CMAKE_COMMAND} --build "${CONSUMER_BINARY}" ${config_args})
run_step("Verbraucher ausfuehren"
    ${CTEST} --test-dir "${CONSUMER_BINARY}" ${ctest_args} --output-on-failure)

message(STATUS "Installation und find_package erfolgreich.")
