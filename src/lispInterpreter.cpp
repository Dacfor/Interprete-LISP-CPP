#include <iostream>
#include <fstream>
#include <vector>
#include <string>

#include "Token.h"
#include "Lexer.h"
#include "Parser.h"
#include "SymbolTable.h"
#include "EvaluationVisitor.h"
#include "PrintVisitor.h"
#include "Exception.h"

int main(int argc, char* argv[])
{
    //  Controllo degli argomenti da riga di comando.
    //  L'opzione facoltativa --print-ast, se presente, precede il nome del file:
    //  invece di eseguire il programma lo ristampa a partire dall'albero sintattico (PrintVisitor)
    bool printAst = false;
    int fileArg = 1; // posizione del nome del file in argv
    if (argc >= 2 && std::string{ argv[1] } == "--print-ast") {
        printAst = true;
        fileArg = 2;
    }

    if (argc <= fileArg) {
        std::cerr << "No input file!" << std::endl;
        std::cerr << "Usage: " << std::endl;
        std::cerr << argv[0] << " [--print-ast] <filename> " << std::endl;
        return EXIT_FAILURE;
    }

    //  Apertura del file sorgente da interpretare
    std::ifstream inputFile{ argv[fileArg] };
    if (!inputFile.is_open()) {
        std::cerr << "Error: Unable to open file " << argv[fileArg] << std::endl;
        return EXIT_FAILURE;
    }

    // Puntatore alla radice dell'AST dichiarato fuori dal try per essere
    // visibile e deallocabile anche nei blocchi catch
    
    Program* program = nullptr;

    try {
        //1: Analisi lessicale (estrazione token dal file)
        //qualunque variabile dichiarata dentro il blocco try muore e viene distrutta all'uscita del blocco
        Lexer tokenize;
        std::vector<Token> inputTokens = tokenize(inputFile);
        inputFile.close();

        // Se il file sorgente e' vuoto, terminiamo con FAILURE (conforme a FAIL_EmptyProgram).
        // Lo standard output resta vuoto come prima; la spiegazione va su standard error,
        // come gli altri messaggi sull'uso del programma, cosi' l'utente non vede un'uscita muta
        if (inputTokens.empty()){
            std::cerr << "Error: the program is empty" << std::endl;
            return EXIT_FAILURE;
        }

        //2: Analisi sintattica (costruzione dell'albero sintattico)
        Parser parse;
        program = parse(inputTokens);


        if (printAst) {
            //3a: Stampa dell'albero sintattico in notazione LISP, senza eseguire il programma
            PrintVisitor print{ std::cout };
            if (program != nullptr) {
                program->accept(print);
            }
        } else {
            //3b: Valutazione semantica (esecuzione delle istruzioni)
            SymbolTable symTab;
            EvaluationVisitor eval{ symTab, std::cout, std::cin};
            if (program !=nullptr) {
                program->accept(eval);// Avvia double dispatch a partire dal root , visitor ricorsiva sul AST
            }
        }

        // Deallocazione RAII dell'intero albero a fine esecuzione
        //alternativa smart pointer renderebbe superfluo il delete dentro i catch perchè il pointer verrebbe distrutto in automatico 
        delete program;
        program = nullptr;
       
    }

    catch (LexicalError const& e) {  //
        std::cout << "(ERROR in tokenizer: " << e.what() << " )" << std::endl; //Lexer
        delete program;
        return EXIT_FAILURE;

    }
   
    catch (SyntaxError const& e) {
        std::cout << "(ERROR in parser: " << e.what() << " )" << std::endl;
        delete program;
        return EXIT_FAILURE;

    }
    catch (EvaluationError const& e) {
        std::cout << "(ERROR in evaluator: " << e.what() << " )" << std::endl;
        delete program;
        return EXIT_FAILURE;
    }
    catch (std::exception const& e) { //ci garantisce che il programma non crashi se avviene un errore non previsto
        std::cout << "(ERROR: " << e.what() << " )" << std::endl;
        delete program;
        return EXIT_FAILURE;

    }

    return EXIT_SUCCESS;
}
