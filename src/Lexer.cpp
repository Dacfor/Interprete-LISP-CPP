#include <sstream>
#include <cctype>
#include <stdexcept>

#include "Lexer.h"

// Metodo per estrarre le cifre successive di una costante numerica
std::string Lexer::tokenizeConstant(std::ifstream& inputFile, std::stringstream& temp) {
	// Per accorgerci se la costante numerica è finita guardiamo il carattere successivo con peek(), senza estrarlo:
	// così il carattere che non fa parte del numero (es: ' ' o ')') resta nello stream e il lexer lo elabora come altro token.
	// A fine file peek() restituisce EOF, che non è una cifra: il ciclo termina senza bisogno di unget()
	while (std::isdigit(inputFile.peek())) {
		temp << static_cast<char>(inputFile.get());
	}
	return temp.str();
}

// Verifica che la costante sia rappresentabile in un intero a 64 bit con segno (il tipo usato dall'interprete).
// Senza questo controllo l'errore emergerebbe solo nel Parser, come eccezione std::out_of_range di std::stoll,
// e l'utente vedrebbe il messaggio generico "(ERROR: stoll )"
void Lexer::checkConstantRange(std::string const& constant, unsigned int rowCount) {
	try {
		static_cast<void>(std::stoll(constant)); //ci interessa solo sapere se la conversione riesce
	} catch (std::out_of_range const&) {
		std::stringstream temp;
		temp << "Numeric constant out of range at line " << rowCount;
		throw LexicalError{ temp.str() };
	}
}

// Metodo principale per scansionare l'intero file ed estrarre i token
void Lexer::tokenizeInputFile(std::ifstream& inputFile, std::vector<Token>& inputTokens) {
	char ch{ };
	unsigned int rowCount{ 1 };

	// get(ch) legge un singolo carattere dallo stream senza saltare gli spazi e diventa false a fine file
	while (inputFile.get(ch)) {
		if (std::isspace(static_cast<unsigned char>(ch))) {
			// Ignoriamo gli spazi ma aggiorniamo il contatore di riga
			if (ch == '\n') rowCount += 1;
		}
		else if (ch == '(') {
			inputTokens.push_back(Token{ Token::LP, Token::id2word[Token::LP], rowCount });
		}
		else if (ch == ')') {
			inputTokens.push_back(Token{ Token::RP, Token::id2word[Token::RP], rowCount });
		}
		else if (ch == '-') {
			// Gestione costante numerica negativa
			// peek() controlla il carattere successivo senza estrarlo (restituisce EOF a fine file)
			if (std::isdigit(inputFile.peek())) {
				char firstDigit = static_cast<char>(inputFile.get());
				if (firstDigit == '0') {
					// Vietati numeri tipo -023 (lo zero non può essere seguito da altre cifre)
					if (std::isdigit(inputFile.peek())) {
						std::stringstream temp; 
						temp << "Invalid numeric constant at line " << rowCount; 
						throw LexicalError{ temp.str() };
					}
					inputTokens.push_back(Token{ Token::CONST, "-0", rowCount });
				} else {
					std::stringstream temp;
					temp << ch << firstDigit;
					tokenizeConstant(inputFile, temp); //legge le cifre successive
					checkConstantRange(temp.str(), rowCount);
					inputTokens.push_back(Token{ Token::CONST, temp.str(), rowCount });
				}
			} else {
				// Il carattere '-' da solo non è un operatore (la sottrazione è SUB)
				std::stringstream temp;
				temp << "Stray character " << ch << " in input at line " << rowCount;
				throw LexicalError{ temp.str() };
			}
		}
		else if (std::isdigit(static_cast<unsigned char>(ch))) {
			// Costante numerica positiva
			if (ch == '0') {
				// Lo zero singolo è valido, ma numeri tipo 007 o 05 sono vietati
				//controllo che non ci siano altre cifre dopo lo 0
				if (std::isdigit(inputFile.peek())) { //Riconosce una cifra numerica
					std::stringstream temp;
					temp << "Invalid numeric constant at line " << rowCount;
					throw LexicalError{ temp.str() };
				}
				inputTokens.push_back(Token{ Token::CONST, "0", rowCount });
			} else {
				// Numero positivo che inizia con cifra significativa 1..9
				std::stringstream temp;
				temp << ch;
				tokenizeConstant(inputFile, temp); //Questa funzione ci permette di ciclare le cofre successive finché non incontra un carattere non numerico
				checkConstantRange(temp.str(), rowCount);
				inputTokens.push_back(Token{ Token::CONST, temp.str(), rowCount }); //Emettiamo un token con stirnga 
			}
		}
		else if (std::isalpha(static_cast<unsigned char>(ch))) {
			// Scansione parola (keyword o identificatore: solo caratteri alfabetici)
			// Come per le costanti usiamo peek(): il carattere che non appartiene alla parola (es: ' ')
			// resta nello stream, altrimenti andrebbe perso alterando la sequenza dei token successivi
			std::stringstream temp;
			temp << ch;
			while (std::isalpha(inputFile.peek())) {
				temp << static_cast<char>(inputFile.get());
			}

			std::string word = temp.str();
			int tag = Token::ID; //Consideriamo la parole come identificatore di var

			// Verifichiamo se la parola è una keyword riservata
			auto it = Token::keywords.find(word);
			if (it != Token::keywords.end()) {
				tag = it->second;
			}
			inputTokens.push_back(Token{ tag, word, rowCount }); //aggiunge a inputTokens il tag con la stringa associata
		}
		else {
			// Qualsiasi altro carattere è un errore lessicale
			std::stringstream temp;
			temp << "Stray character " << ch << " in input at line " << rowCount;
			throw LexicalError{ temp.str() };
		}
	}
}
