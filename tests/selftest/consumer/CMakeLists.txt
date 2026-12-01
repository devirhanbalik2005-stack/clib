# Verbraucherprojekt: nutzt eine installierte clib wie ein fremdes Projekt.
cmake_minimum_required(VERSION 3.25)
project(clib_consumer LANGUAGES C)

find_package(clib 0.1 REQUIRED COMPONENTS selftest)

add_executable(consumer main.c)
set_target_properties(consumer PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_link_libraries(consumer PRIVATE clib::selftest)

# Shared-Builds unter Windows: DLLs neben das Programm kopieren.
if(WIN32)
    # Bei statischen Builds ist die Liste leer; dann wird nichts kopiert.
    add_custom_command(TARGET consumer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E
            $<IF:$<BOOL:$<TARGET_RUNTIME_DLLS:consumer>>,copy_if_different,true>
            $<TARGET_RUNTIME_DLLS:consumer> $<TARGET_FILE_DIR:consumer>
        COMMAND_EXPAND_LISTS)
endif()

enable_testing()
add_test(NAME consumer COMMAND consumer)
