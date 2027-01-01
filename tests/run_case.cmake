# Esegue l'interprete su un programma e confronta il risultato con quello atteso.
#
# Uso (lo invoca CTest, vedi tests/CMakeLists.txt):
#   cmake -DINTERPRETER=<eseguibile> -DSOURCE=<caso.txt> -DEXPECTED_EXIT=<0|1>
#         -DEMPTY_INPUT=<file vuoto> [-DOPTION=<opzione dell'interprete>] -P run_case.cmake
#
# Accanto a <caso>.txt ci sono:
#   <caso>.out  output atteso su standard output (obbligatorio)
#   <caso>.in   testo passato su standard input (facoltativo, per INPUT)
#   <caso>.err  output atteso su standard error (facoltativo; se manca deve essere vuoto)

foreach(var INTERPRETER SOURCE EXPECTED_EXIT EMPTY_INPUT)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "Variabile mancante: ${var}")
    endif()
endforeach()

get_filename_component(case_dir "${SOURCE}" DIRECTORY)
get_filename_component(case_name "${SOURCE}" NAME_WE)
set(case_base "${case_dir}/${case_name}")

if(NOT EXISTS "${case_base}.out")
    message(FATAL_ERROR "Manca il file con l'output atteso: ${case_base}.out")
endif()

# Senza un file .in lo standard input e' vuoto: il test non resta mai in attesa della tastiera
set(input_file "${EMPTY_INPUT}")
if(EXISTS "${case_base}.in")
    set(input_file "${case_base}.in")
endif()

# L'eventuale opzione (es. --print-ast) precede il nome del file
set(command "${INTERPRETER}")
if(DEFINED OPTION)
    list(APPEND command "${OPTION}")
endif()
list(APPEND command "${SOURCE}")

execute_process(
    COMMAND ${command}
    INPUT_FILE "${input_file}"
    OUTPUT_VARIABLE actual_out
    ERROR_VARIABLE actual_err
    RESULT_VARIABLE actual_exit
)

file(READ "${case_base}.out" expected_out)
set(expected_err "")
if(EXISTS "${case_base}.err")
    file(READ "${case_base}.err" expected_err)
endif()

# Su Windows i fine riga possono essere \r\n: li uniformiamo prima del confronto
foreach(var actual_out actual_err expected_out expected_err)
    string(REPLACE "\r\n" "\n" ${var} "${${var}}")
endforeach()

set(failures "")
if(NOT actual_exit STREQUAL EXPECTED_EXIT)
    string(APPEND failures "- codice di uscita: atteso ${EXPECTED_EXIT}, ottenuto ${actual_exit}\n")
endif()
if(NOT actual_out STREQUAL expected_out)
    string(APPEND failures "- standard output diverso\n--- atteso ---\n${expected_out}--- ottenuto ---\n${actual_out}--------------\n")
endif()
if(NOT actual_err STREQUAL expected_err)
    string(APPEND failures "- standard error diverso\n--- atteso ---\n${expected_err}--- ottenuto ---\n${actual_err}--------------\n")
endif()

if(failures)
    message(FATAL_ERROR "${case_name} FALLITO\n${failures}")
endif()
