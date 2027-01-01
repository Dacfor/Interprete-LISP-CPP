#ifndef EVALUATION_VISITOR_H
#define EVALUATION_VISITOR_H

#include <iostream>
#include <string>
#include <cstdint>
#include <limits>

#include "Visitor.h"
#include "Syntax.h"
#include "SymbolTable.h"
#include "Token.h"
#include "Exception.h"

// Esecutore semantico dell'interprete:
// Visita l'AST eseguendo le istruzioni e calcolando le espressioni.
class EvaluationVisitor : public Visitor {
public:
    EvaluationVisitor(SymbolTable& st, std::ostream& con = std::cout, std::istream& in = std::cin)
        : symbolTable_{ st }, console_{ con }, inStream_{ in } {}

    void visit(Program const& p) override {
        if (p.rootBlock_) {
            p.rootBlock_->accept(*this);
        }
    }

    void visit(BlockStmt const& b) override {
        for (Statement* stmt : b.statements_) {
            stmt->accept(*this);
        }
    }

    void visit(SetStmt const& s) override {
        s.expr_->accept(*this);
        symbolTable_.setValue(s.varId_, numAccumulator_);
    }

    void visit(InputStmt const& i) override {
        int64_t val;
        if (!(inStream_ >> val)) {
            throw EvaluationError{ "Invalid numeric input from console." };
        }
        symbolTable_.setValue(i.varId_, val);
    }

    void visit(PrintStmt const& p) override {
        p.expr_->accept(*this);
        console_ << numAccumulator_ << std::endl;
    }

    void visit(IfStmt const& stmt) override {
        stmt.guard_->accept(*this);
        if (boolAccumulator_) {
            stmt.thenBlock_->accept(*this);
        } else {
            stmt.elseBlock_->accept(*this);
        }
    }

    void visit(WhileStmt const& w) override {
        while (true) {
            w.guard_->accept(*this);
            if (!boolAccumulator_) {
                break;
            }
            w.body_->accept(*this);
        }
    }

    void visit(NumberNode const& n) override {
        numAccumulator_ = n.val_;
    }

    void visit(VariableNode const& v) override {
        numAccumulator_ = symbolTable_.getValue(v.id_);
    }

    void visit(BinaryNumOpNode const& o) override {
        o.left_->accept(*this);
        int64_t leftVal = numAccumulator_; // Salviamo il sinistro sullo stack C++ perchè poi  con o.right_->accept(*this); sovrascrive numAccuulator_;

        o.right_->accept(*this);
        int64_t rightVal = numAccumulator_; // Ora leggiamo il valore destro

        // In C++ l'overflow di interi con segno e' comportamento indefinito (e INT64_MIN / -1 fa terminare
        // il processo con un segnale): verifichiamo prima di calcolare e segnaliamo un errore di valutazione
        switch (o.opCode_) {
            case Token::ADD:
                if (addOverflows(leftVal, rightVal)) {
                    throw EvaluationError{ "Integer overflow in ADD." };
                }
                numAccumulator_ = leftVal + rightVal;
                break;
            case Token::SUB:
                if (subOverflows(leftVal, rightVal)) {
                    throw EvaluationError{ "Integer overflow in SUB." };
                }
                numAccumulator_ = leftVal - rightVal;
                break;
            case Token::MUL:
                if (mulOverflows(leftVal, rightVal)) {
                    throw EvaluationError{ "Integer overflow in MUL." };
                }
                numAccumulator_ = leftVal * rightVal;
                break;
            case Token::DIV:
                if (rightVal == 0) {
                    throw EvaluationError{ "Division by zero." };
                }
                if (leftVal == kMin && rightVal == -1) { // unico caso in cui il quoziente non e' rappresentabile
                    throw EvaluationError{ "Integer overflow in DIV." };
                }
                numAccumulator_ = leftVal / rightVal;
                break;
            default:
                throw EvaluationError{ "Unknown arithmetic operator." };
        }
    }

    void visit(BoolConstNode const& b) override {
        boolAccumulator_ = b.val_;
    }

    void visit(RelOpNode const& r) override {
        r.left_->accept(*this);
        int64_t leftVal = numAccumulator_;

        r.right_->accept(*this);
        int64_t rightVal = numAccumulator_;

        switch (r.opCode_) {
            case Token::LT: boolAccumulator_ = (leftVal < rightVal); break;
            case Token::GT: boolAccumulator_ = (leftVal > rightVal); break;
            case Token::EQ: boolAccumulator_ = (leftVal == rightVal); break;
            default:
                throw EvaluationError{ "Unknown relational operator." };
        }
    }

    // Valutazione cortocircuitata (Short-Circuit) per AND e OR
    void visit(BoolBinaryOpNode const& b) override {
        b.left_->accept(*this);
        bool leftRes = boolAccumulator_;

        if (b.opCode_ == Token::AND) {
            if (!leftRes) {
                boolAccumulator_ = false;
                return; // Cortocircuito: il destro non viene valutato
            }
            b.right_->accept(*this);
            bool rightRes = boolAccumulator_;
            boolAccumulator_ = (leftRes && rightRes);
        } else if (b.opCode_ == Token::OR) {
            if (leftRes) {
                boolAccumulator_ = true;
                return; // Cortocircuito: il destro non viene valutato
            }
            b.right_->accept(*this);
            bool rightRes = boolAccumulator_;
            boolAccumulator_ = (leftRes || rightRes);
        } else {
            throw EvaluationError{ "Unknown boolean operator." };
        }
    }

    void visit(BoolNotNode const& n) override {
        n.expr_->accept(*this);
        boolAccumulator_ = !boolAccumulator_;
    }

private:
    static constexpr int64_t kMax = std::numeric_limits<int64_t>::max();
    static constexpr int64_t kMin = std::numeric_limits<int64_t>::min();

    // Controlli di overflow fatti senza mai eseguire l'operazione che potrebbe traboccare:
    // si confronta un operando con il margine rimasto rispetto a kMax / kMin

    // a + b esce dall'intervallo se b > 0 e a supera kMax - b, oppure se b < 0 e a e' sotto kMin - b
    static bool addOverflows(int64_t a, int64_t b) {
        return (b > 0 && a > kMax - b) || (b < 0 && a < kMin - b);
    }

    // a - b: stesso ragionamento con il segno di b invertito
    static bool subOverflows(int64_t a, int64_t b) {
        return (b < 0 && a > kMax + b) || (b > 0 && a < kMin + b);
    }

    // a * b: in base ai segni il prodotto puo' superare kMax (segni concordi) o scendere sotto kMin (segni discordi).
    // Le divisioni usate per il confronto non traboccano mai: il divisore e' diverso da zero e non si calcola mai kMin / -1
    static bool mulOverflows(int64_t a, int64_t b) {
        if (a == 0 || b == 0) {
            return false;
        }
        if (a > 0) {
            return b > 0 ? a > kMax / b : b < kMin / a;
        }
        return b > 0 ? a < kMin / b : b < kMax / a;
    }

    SymbolTable& symbolTable_;
    std::ostream& console_;
    std::istream& inStream_;
    //Nel pattern visitor standdard i method sono void visit(), abbiamo bisogno di registri per far arrivare i risultati
    int64_t numAccumulator_{ 0 };   // Registro per espressioni numeriche
    bool boolAccumulator_{ false }; // Registro per espressioni booleane
};

#endif
