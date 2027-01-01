# LispInterpreter

A complete interpreter for a subset of LISP, written in **C++17** with no external dependencies.

The interpreter processes source files through a classic **three-stage pipeline**: lexical analysis, syntax analysis via recursive descent parsing, and semantic evaluation using the **Visitor pattern** on an Abstract Syntax Tree (AST).

## Architecture

```
Source file (.txt) → Lexer → Token stream → Parser → AST → EvaluationVisitor → Output
                                                         └→ PrintVisitor (--print-ast)
```

The sources are in `src/`; the UML class diagram is in `docs/UML_Interpreter_Lisp.pdf`.

### Lexer (`Lexer.h/.cpp`)

Scans the source file character by character and produces a `vector<Token>`; every token remembers the line it comes from, for error messages. Recognizes parentheses, keywords (`BLOCK`, `SET`, `IF`, `WHILE`, `ADD`, `SUB`, etc.), integer constants (including negatives), and alphabetic identifiers. Rejects invalid characters, malformed numeric literals (e.g. leading zeros like `007`) and constants that do not fit in 64 bits.

### Parser (`Parser.h/.cpp`)

Recursive descent parser, with one function per grammar rule, that builds an AST from the token stream. The AST node hierarchy is split into three independent abstract base types defined in `Syntax.h`:

- **`Statement`** — `BlockStmt`, `SetStmt`, `InputStmt`, `PrintStmt`, `IfStmt`, `WhileStmt`
- **`NumExpr`** — `NumberNode`, `VariableNode`, `BinaryNumOpNode`
- **`BoolExpr`** — `BoolConstNode`, `RelOpNode`, `BoolBinaryOpNode`, `BoolNotNode`

This strict separation prevents the parser from confusing statements with expressions at the type level.

### Visitor (`Visitor.h`)

Abstract interface with a pure virtual `visit()` overload for every AST node. Each node implements `accept(Visitor&)` calling `visitor.visit(*this)`, enabling **double dispatch** at runtime. Two concrete visitors are provided:

- **`EvaluationVisitor`** — Executes the program. Uses two accumulator registers (`int64_t` for numeric results, `bool` for boolean results) to propagate values across recursive visits. Implements **short-circuit evaluation** for `AND`/`OR`.
- **`PrintVisitor`** — Prints the AST back in LISP notation on a single line. It is used by the `--print-ast` option and is useful for debugging the parser.

### Symbol Table (`SymbolTable.h`)

Stores global variables as `unordered_map<string, int64_t>`. Throws on access to undeclared variables.

### Error Handling (`Exception.h`)

Three custom exception types derived from `std::runtime_error`:

- `LexicalError` — invalid characters, malformed or out-of-range constants
- `SyntaxError` — grammar violations, mismatched parentheses, nesting deeper than the limit
- `EvaluationError` — runtime errors (division by zero, undeclared variables, integer overflow, invalid input)

`main` catches them and prints one line on standard output (see [Errors](#errors)).

### Memory Management

AST nodes use **raw pointers** with manual recursive deallocation in destructors — each parent node deletes its children, cascading down the tree. The parser uses `try-catch` blocks to clean up partially built subtrees on exceptions. The test suite is also run on a build with AddressSanitizer and UndefinedBehaviorSanitizer (see [Tests](#tests)), which makes a test fail if a memory error or a leak is detected.

## Grammar

```
program     → stmt_block
stmt_block  → statement | ( BLOCK statement+ )
statement   → ( SET ID num_expr )
            | ( INPUT ID )
            | ( PRINT num_expr )
            | ( IF bool_expr stmt_block stmt_block )
            | ( WHILE bool_expr stmt_block )
num_expr    → CONST | ID | ( ADD|SUB|MUL|DIV num_expr num_expr )
bool_expr   → TRUE | FALSE
            | ( LT|GT|EQ num_expr num_expr )
            | ( AND|OR bool_expr bool_expr )
            | ( NOT bool_expr )
```

### Lexical rules

- **Keywords** are written in upper case and are case-sensitive: `BLOCK`, `SET`, `INPUT`, `PRINT`, `IF`, `WHILE`, `ADD`, `SUB`, `MUL`, `DIV`, `LT`, `GT`, `EQ`, `AND`, `OR`, `NOT`, `TRUE`, `FALSE`.
- **`ID`** (variable name) is a sequence of letters only (`a`–`z`, `A`–`Z`) that is not a keyword. Digits and underscores are not allowed: `x1` is read as the identifier `x` followed by the constant `1`.
- **`CONST`** is an integer constant: `0`, or a sequence of digits that does not start with `0`, optionally preceded by `-` (with no space in between). `007` and `+5` are rejected. The value must fit in a signed 64-bit integer.
- Spaces, tabs and line breaks (Unix or Windows) separate tokens and are otherwise ignored.
- There is no syntax for comments.

### Semantics

- All values are signed 64-bit integers. Variables are global, are created by the first `SET` or `INPUT`, and reading a variable that was never assigned is an error.
- `( PRINT e )` writes the value of `e` followed by a line break on standard output.
- `( INPUT x )` reads one integer from standard input; values are separated by spaces or line breaks.
- `DIV` is integer division truncated toward zero: `(DIV -7 2)` is `-3`. Dividing by zero is an error.
- `ADD`, `SUB`, `MUL` and `DIV` stop the program with an error if the result does not fit in 64 bits, instead of silently wrapping around.
- `LT`, `GT` and `EQ` compare two numeric expressions (less than, greater than, equal).
- `AND` and `OR` are short-circuit: the second operand is evaluated only when it is needed.
- `IF` always needs both branches; `WHILE` repeats its body as long as the condition is true.
- A `BLOCK` contains at least one statement and cannot directly contain another `BLOCK`. A program is a single statement or a single `BLOCK`.
- Expressions and statements can be nested up to 200 levels (`Parser::kMaxNestingDepth`); deeper programs are rejected with a syntax error rather than risking a stack overflow in the recursive parser.

### Errors

Errors found in the program are reported with one line on **standard output**, and the exit code is 1:

```
(ERROR in tokenizer: Stray character _ in input at line 1 )
(ERROR in parser: Missing right parenthesis, found '3' at line 2 )
(ERROR in evaluator: Division by zero. )
```

Tokenizer and parser errors carry the line number. The whole file is analysed before anything is executed, so a program with a lexical or syntax error produces no other output. A runtime error stops the program at that point: what was printed before stays.

Problems with the command line (no file name, file that cannot be opened, empty file) are reported on standard error, also with exit code 1.

## Build

With CMake (3.16 or newer):

```bash
cmake -S . -B build
cmake --build build
```

The executable is `build/lispInterpreter` (with Visual Studio generators: `build/Release/lispInterpreter.exe`, after `cmake --build build --config Release`). Without CMake, a single compiler invocation is enough:

```bash
g++ -std=c++17 -O2 -o lispInterpreter src/*.cpp
```

The CMake project enables a strict set of warnings (`-Wall -Wextra -Wpedantic -Wshadow -Wconversion ...` on GCC and Clang, `/W4` on MSVC) and has two options for development:

| Option | Effect |
|---|---|
| `-DLISP_WARNINGS_AS_ERRORS=ON` | warnings stop the build |
| `-DLISP_SANITIZE=ON` | builds with AddressSanitizer and UndefinedBehaviorSanitizer (GCC and Clang) |

```bash
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug -DLISP_SANITIZE=ON -DLISP_WARNINGS_AS_ERRORS=ON
cmake --build build-san
```

## Usage

```bash
./build/lispInterpreter <source_file.txt>
```

The program is read from the file; the values requested by `INPUT` are read from standard input:

```bash
./build/lispInterpreter examples/gcd.txt < examples/gcd.in      # prints 21
echo 12 | ./build/lispInterpreter examples/factorial.txt        # prints 479001600
```

With `--print-ast` the program is not executed: it is parsed and printed back from the syntax tree, on one line. It is a quick way to see how the parser understood a source file:

```bash
./build/lispInterpreter --print-ast examples/gcd.txt
```

```
(BLOCK (INPUT a) (INPUT b) (WHILE (NOT (EQ b 0)) (BLOCK (SET remainder (SUB a (MUL (DIV a b) b))) (SET a b) (SET b remainder))) (PRINT a))
```

## Examples

The `examples/` directory contains six programs (factorial, Fibonacci, primes, greatest common divisor, Collatz, power) with sample input and expected output: see [`examples/README.md`](examples/README.md).

A small program, to give the idea (factorial of 10):

```lisp
(BLOCK
  (SET n 10)
  (SET result 1)
  (WHILE (GT n 0)
    (BLOCK
      (SET result (MUL result n))
      (SET n (SUB n 1))))
  (PRINT result))
```
Output: `3628800`

## Tests

The `tests/cases/` directory contains end-to-end test cases. Each case is a program (`.txt`) with its expected standard output (`.out`) and, when the program uses `INPUT`, the text fed to standard input (`.in`). The prefix of the file name says how the case is run:

- **`PASS_*`** — correct programs (arithmetic, variables, `IF`/`WHILE`, boolean expressions, short-circuit evaluation, limits of the 64-bit range, Windows line endings, ...); the interpreter must exit with code 0
- **`FAIL_*`** — error cases (empty program, division by zero, integer overflow, mismatched parentheses, undefined variables, lexical errors, missing operands, ...); the interpreter must print the expected error and exit with code 1
- **`PRINT_*`** — programs run with `--print-ast`; the output is the program printed back from the syntax tree

The programs in `examples/` are run as well (`EXAMPLE_*`), together with two checks on the command line (`CLI_*`).

After building with CMake, run them with:

```bash
ctest --test-dir build --output-on-failure
```

Each test runs the interpreter on one case and compares standard output and exit code with the expected ones (`tests/run_case.cmake`). When a case has a `.err` file, standard error is compared too. To add a case, put a new `.txt`/`.out` pair in `tests/cases/` and build again: CMake picks it up from the file name.

### Continuous integration

A GitHub Actions workflow (`.github/workflows/ci.yml`) builds the project with warnings treated as errors and runs the test suite on every push and pull request, in five configurations: GCC on Linux, GCC and Clang on Linux with sanitizers, Clang on macOS, and MSVC on Windows.

## Known limitations

- The language specification of the course is not part of this repository: the grammar and the rules above describe what the code does.
- No comments, no remainder operator, no negative form of an expression (`-x` is written `(SUB 0 x)`).
- Nesting is limited to 200 levels, as described above.
- A `WHILE` whose condition never becomes false runs forever: there is no execution limit.

## Project Structure

```
├── src/
│   ├── lispInterpreter.cpp     # main — orchestrates the 3 phases
│   ├── Token.h / Token.cpp     # Token definition and keyword map
│   ├── Lexer.h / Lexer.cpp     # Lexical analyzer
│   ├── Syntax.h / Syntax.cpp   # AST node hierarchy + accept()
│   ├── Parser.h / Parser.cpp   # Recursive descent parser
│   ├── Visitor.h               # Abstract Visitor interface
│   ├── EvaluationVisitor.h     # Semantic evaluator
│   ├── PrintVisitor.h          # AST pretty-printer
│   ├── SymbolTable.h           # Variable storage
│   └── Exception.h             # Custom exceptions
├── examples/                   # Example programs with sample input and output
├── tests/
│   ├── cases/                  # PASS_* / FAIL_* / PRINT_* programs with expected output
│   ├── run_case.cmake          # Runs one case and compares the result
│   └── CMakeLists.txt          # Registers every case with CTest
├── docs/
│   └── UML_Interpreter_Lisp.pdf # UML class diagram
├── .github/workflows/ci.yml    # Build and tests on Linux, macOS and Windows
└── CMakeLists.txt
```
