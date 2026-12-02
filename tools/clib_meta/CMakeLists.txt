# clib_meta: Metadaten-Werkzeug (reines C11, keine Fremdabhaengigkeit).
# Laeuft beim Build auf dem Entwicklungsrechner; kein Teil der Bibliotheken.

add_library(clib_meta_core STATIC
    src/check.c
    src/cscan.c
    src/generate.c
    src/json.c
    src/util.c)
target_include_directories(clib_meta_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
clib_target_defaults(clib_meta_core)

add_executable(clib_meta src/main.c)
target_link_libraries(clib_meta PRIVATE clib_meta_core)
clib_target_defaults(clib_meta)

install(TARGETS clib_meta RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(CLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()
