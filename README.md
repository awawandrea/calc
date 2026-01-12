# calc

Simple command-line calculator written in C.

## Building

The code currently depends on GNU readline and GNU getopts.

To build it simply run `make`. The code can also be installed via `make
install` or `make DESTDIR=<install_dir> install`.

## Limitations

Parsing is implemented via [recursive
descent](https://en.wikipedia.org/wiki/Recursive_descent_parser) so the maximum
depth of an expression is limited by the stack size of the program. Most
compilers are limited in this way so it is not a big issue.

The history of the calculator grows with each operation and consumes memory.
This may not be desired if running as a script over a long file or a pipe which
outputs many lines. This could be solved by disabling the history feature in
script mode or removing it entirely, however it is not a big issue.

## Grammar in BNF

```
<line> ::= <assignment> | <add-expression>

<assignment> ::= <identifier> "=" <add-expression>

<identifier> ::= <letter> <identifier-character>*
               | "_" <indentifier-character>+

<letter> ::= "a"-"z" | "A"-"Z"

<identifier-character> ::= <letter> | <digit> | "_"

<digit> ::= "0"-"9"

<add-expression> ::= <add-expression> <add-operator> <mult-expression>
                   | <sign> <mult-expression>

<add-operator> ::= "+" | "-"

<sign> ::= "-" | ""

<mult-expression> ::= <mult-expression> <mult-operator> <exp-expression>
                    | <exp-expression>

<mult-operator> ::= "*" | "/" | "%"

<exp-expression> ::= <num-expression> "^" <exp-expression>
                   | <num-expression>

<num-expression> ::= <history-reference>
                   | <number>
                   | "(" <add-expression> ")"
                   | <identifier>
                   | <identifier> "(" <add-expresion> ")"

<history-reference> ::= "$" <sign> <digit>+
                      | "_"

<number> ::= whatever scanf %lf accepts lmao
```
