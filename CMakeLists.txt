cmake_minimum_required(VERSION 3.16)
project(LispInterpreter LANGUAGES CXX)

# Il progetto usa solo C++17 standard (nessuna estensione del compilatore)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Senza indicazioni esplicite compiliamo ottimizzato
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(LISP_WARNINGS_AS_ERRORS "Tratta i warning del compilatore come errori" OFF)
option(LISP_SANITIZE "Compila con AddressSanitizer e UndefinedBehaviorSanitizer (GCC/Clang)" OFF)

add_executable(lispInterpreter
    src/lispInterpreter.cpp
    src/Lexer.cpp
    src/Parser.cpp
    src/Syntax.cpp
    src/Token.cpp
)

# Warning severi: il codice deve compilare pulito con queste opzioni
if(MSVC)
    target_compile_options(lispInterpreter PRIVATE /W4 /permissive-)
    if(LISP_WARNINGS_AS_ERRORS)
        target_compile_options(lispInterpreter PRIVATE /WX)
    endif()
else()
    target_compile_options(lispInterpreter PRIVATE
        -Wall -Wextra -Wpedantic
        -Wshadow -Wconversion -Wsign-conversion
        -Wold-style-cast -Wnon-virtual-dtor -Woverloaded-virtual
    )
    if(LISP_WARNINGS_AS_ERRORS)
        target_compile_options(lispInterpreter PRIVATE -Werror)
    endif()
endif()

# Sanitizer: trovano a runtime errori di memoria (use-after-free, leak) e
# comportamenti indefiniti (overflow con segno, ecc.). Con -fno-sanitize-recover
# il programma termina con errore alla prima violazione, cosi' i test falliscono.
if(LISP_SANITIZE)
    if(MSVC)
        message(FATAL_ERROR "LISP_SANITIZE e' supportato solo con GCC e Clang")
    endif()
    target_compile_options(lispInterpreter PRIVATE
        -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g)
    target_link_options(lispInterpreter PRIVATE -fsanitize=address,undefined)
endif()

# Test end-to-end: `ctest --test-dir build` dopo la compilazione
enable_testing()
add_subdirectory(tests)
