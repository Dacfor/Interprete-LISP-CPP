# Test end-to-end: ogni file tests/cases/<nome>.txt e' un programma che viene
# eseguito dall'interprete; output e codice di uscita sono confrontati con
# quelli attesi da run_case.cmake.
#
#   PASS_<nome>.txt   programma corretto: deve terminare con codice 0
#   FAIL_<nome>.txt   programma errato: deve stampare l'errore e terminare con codice 1
#   PRINT_<nome>.txt  programma corretto eseguito con --print-ast: l'interprete deve
#                     ristampare il programma dall'albero sintattico senza eseguirlo

# File vuoto usato come standard input per i casi senza file .in
set(empty_input "${CMAKE_CURRENT_BINARY_DIR}/empty_input.txt")
file(WRITE "${empty_input}" "")

file(GLOB case_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/cases/*.txt")

foreach(source IN LISTS case_sources)
    get_filename_component(name "${source}" NAME_WE)

    set(option "")
    if(name MATCHES "^PASS_")
        set(expected_exit 0)
    elseif(name MATCHES "^FAIL_")
        set(expected_exit 1)
    elseif(name MATCHES "^PRINT_")
        set(expected_exit 0)
        set(option "-DOPTION=--print-ast")
    else()
        message(FATAL_ERROR "Il nome del caso di test deve iniziare con PASS_, FAIL_ o PRINT_: ${source}")
    endif()

    add_test(
        NAME ${name}
        COMMAND ${CMAKE_COMMAND}
            -DINTERPRETER=$<TARGET_FILE:lispInterpreter>
            -DSOURCE=${source}
            -DEXPECTED_EXIT=${expected_exit}
            -DEMPTY_INPUT=${empty_input}
            ${option}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/run_case.cmake
    )
    # Un ciclo infinito introdotto per errore non deve bloccare la suite
    set_tests_properties(${name} PROPERTIES TIMEOUT 10)
endforeach()

# Anche i programmi di esempio sono casi di test: ognuno viene eseguito con il
# suo file .in e deve produrre il contenuto del file .out
file(GLOB example_sources CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/examples/*.txt")

foreach(source IN LISTS example_sources)
    get_filename_component(name "${source}" NAME_WE)
    add_test(
        NAME EXAMPLE_${name}
        COMMAND ${CMAKE_COMMAND}
            -DINTERPRETER=$<TARGET_FILE:lispInterpreter>
            -DSOURCE=${source}
            -DEXPECTED_EXIT=0
            -DEMPTY_INPUT=${empty_input}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/run_case.cmake
    )
    set_tests_properties(EXAMPLE_${name} PROPERTIES TIMEOUT 10)
endforeach()

# Uso da riga di comando: senza argomenti o con un file inesistente
# l'interprete deve spiegare il problema (qui si controlla solo il messaggio)
add_test(NAME CLI_NoArguments COMMAND lispInterpreter)
set_tests_properties(CLI_NoArguments PROPERTIES PASS_REGULAR_EXPRESSION "Usage")

add_test(NAME CLI_MissingFile COMMAND lispInterpreter "${CMAKE_CURRENT_SOURCE_DIR}/cases/does_not_exist.txt")
set_tests_properties(CLI_MissingFile PROPERTIES PASS_REGULAR_EXPRESSION "Unable to open file")
