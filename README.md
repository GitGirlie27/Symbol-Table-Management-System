# Symbol Table Management System (MiniC front end in C++)

A console program that implements a **symbol table** (hash table with chaining and a scope stack) and uses it inside a small compiler front end for **MiniC**, a subset of C. It was written for the *Compiler Construction (CS-415)* complex computing problem (CCP) at The University of Faisalabad.

The whole program is one source file, `symbol_table.cpp` (554 lines), and uses only the C++ standard library.

## Features

- **Symbol table** – hash table of 10 buckets with chaining; hash = sum of the character codes of the name modulo 10.
- **Scope management** – nested scopes (global, blocks, functions) with shadowing and per-scope offsets (int and float 4 bytes, bool 1 byte). A scope's symbols are printed when the scope closes.
- **Scanner** – hand-written; skips `//` and `/* */` comments, tracks line numbers, reports invalid tokens, invalid characters and unterminated comments.
- **Parser** – recursive descent, one function per grammar rule, with panic-mode error recovery (skips to the next `;` or `}`).
- **Semantic checks** – duplicate and undeclared names, type mismatch (an `int` may be stored in a `float`), `bool` used in arithmetic, wrong argument count, function used as a variable.
- **Three-address code** – quadruples with scope-qualified names such as `a@block1`.
- **Menu** – insert, search, update, delete and display symbols by hand, or read a MiniC file.

## MiniC subset

| Supported | Not supported |
|---|---|
| `int`, `float`, `bool`; declarations with an optional initialiser | arrays, `%`, strings, `char`, pointers, structs |
| functions with parameters, `return`, function calls | function prototypes (a function must be defined before it is called) |
| nested blocks, `if` / `else`, `while`, assignment | `for` loops, the preprocessor |
| `+ - * /` and `< > <= >= == !=`, `//` and `/* */` comments | |

## Build and run

Requirements: a C++11 compiler (for example g++). Tested with g++ 13.3.0 on Ubuntu 24.04.

```bash
g++ -std=c++11 -Wall -Wextra -O2 -o symbol_table symbol_table.cpp
./symbol_table
```

The build gives no warnings.

## Menu

| Choice | Action |
|---|---|
| 1 | Insert a variable (asks for name, scope, type and value, for example `int 10`) |
| 2 | Search a variable by name and scope |
| 3 | Update the value of a variable |
| 4 | Delete a variable |
| 5 | Display the symbol table |
| 6 | Read and compile a MiniC file |
| 7 | Exit |

The scope is `global`, `block1`, `block2`, … or a function name.

## Example

`tests/t01_valid_scopes.txt`:

```c
int a = 5;
float b;
b = a + 2.5;
{
  float a = 1.5;
}
```

Run `./symbol_table`, choose `6` and type `tests/t01_valid_scopes.txt`:

```
Closing scope block1:
------------------------------------------------------------------------------
Name          Kind      Type    Value       Scope       Level  Offset  Line
------------------------------------------------------------------------------
a             var       float   1.5         block1      1      0       5
------------------------------------------------------------------------------

Total errors: 0

THREE-ADDRESS CODE (QUADRUPLES)
Op        Arg1          Arg2          Result
----------------------------------------------
=         5                           a
+         a             2.5           t1
=         t1                          b
=         1.5                         a@block1
```

## Tests

The `tests/` folder holds 24 MiniC input files (`t01` to `t24`) and `run_tests.sh`, which runs 32 test cases: valid programs, invalid programs, boundary inputs (empty file, comments only, 40 nested blocks, a generated 3000-line file), menu operations, four probes for known defects and two checks of behaviour outside MiniC.

```bash
chmod +x tests/run_tests.sh
./tests/run_tests.sh
```

Expected last line: `ALL TESTS PASSED (4 known limitations documented)`. On Windows use Git Bash, MSYS2 or WSL, and set `EXE=./symbol_table.exe` if needed.

## Known limitations

The code is published as submitted, and these defects are present in it. Each one is documented in the project report and reproduced by a test.

| ID | Description |
|---|---|
| D-01 | A syntax error in a function header leaves the function scope open, so later declarations are stored in that scope and some are lost. |
| D-02 | Delete only clears the active flag, and display prints every entry, so a deleted symbol is still listed. |
| D-03 | `return` outside a function is accepted without an error. |
| D-04 | After an assignment from an expression the Value column shows the temporary (`t1`), not a computed value. |
| D-05 | A function called before its definition is reported as undeclared (single pass, no prototypes). *By design.* |
| D-06 | Arrays and `%` are outside MiniC; one array declaration gives several follow-up errors. *By design.* |
| D-07 | The hash adds character codes and uses 10 buckets, so anagrams collide and the chains grow with the number of symbols. Measured run times: 500 symbols 4 ms, 5 000 symbols 33 ms, 20 000 symbols 790 ms, 50 000 symbols 7 592 ms. |
| D-08 | Symbols inserted from the menu get line 0 and offset 0. *By design.* |
| D-09 | One mistake can give two messages, for example `expected ')'` followed by an unexpected `}`. |

## Repository layout

```
symbol_table.cpp      the whole program
tests/                MiniC test inputs (t01 to t24) and run_tests.sh
DESIGN.md             short design notes
README.md             this file
```

## Authors

- Tehreem Fatima (2023-BS-AI-026)
- Amna Shahzad (2023-BS-AI-027)
- Muneeb Sajid (2023-BS-AI-028)

Course: Compiler Construction (CS-415), Department of Computer Science, The University of Faisalabad. Instructor: Mr. M. Arham.
