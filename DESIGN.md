# Symbol Table Management System: Design

```
source file -> Scanner -> Parser -> Type check -> Three-address code
                  |          |           |               |
                  +------ SYMBOL TABLE (hash table + scopes) ------+
```

| Phase | Use of the symbol table |
|---|---|
| Scanner | Produces tokens; in this design it does not insert (the parser does, because it knows type and scope) |
| Parser | Inserts on declaration, looks up on use, enters and exits scopes |
| Type check | Reads types and parameter lists |
| Code generation | Reads names and scopes to build quadruples |

## Grammar
```
program -> stmt*
stmt    -> type ID ( params ) block | type ID [= expr] {, ID [= expr]} ;
         | ID = expr ; | ID ( args ) ; | return expr ; | block
         | if ( expr ) stmt [else stmt] | while ( expr ) stmt
block   -> { stmt* }
expr    -> sum [relop sum]
sum     -> term {(+|-) term}
term    -> factor {(*|/) factor}
factor  -> NUM | true | false | ID | ID ( args ) | ( expr )
```
A dangling `else` joins the nearest `if`. Offsets restart in each scope (int and float 4 bytes, bool 1).

## Expected test results
| File | Expected |
|---|---|
| test1_valid.txt | 0 errors, inner `a` is separate |
| test2_valid.txt | 0 errors, function, loop and if |
| test3_invalid.txt | invalid token, duplicate, undeclared, syntax error |
| test4_invalid.txt | two type mismatches, one undeclared |
| test5_invalid.txt | wrong argument count, missing `;` |
