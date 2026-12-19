# CVM++ language v1

This document defines observable source-language behavior. [The baseline ISA](isa.md) defines its execution model. The examples below are acceptance cases for future compiler and VM implementations.

## Tokens and source positions

Source is a byte sequence. Names are case-sensitive ASCII and match `[A-Za-z_][A-Za-z0-9_]*`. Scan the longest name before testing for a keyword. The reserved words are `let if else while print input true false`. Thus `letter` and `Let` are identifiers. Integers match `[0-9]+` in base ten, including leading zeros. Signs are separate tokens. Literal range checking happens after lexing.

Skip space, tab, CR and LF between tokens. Match the longest available operator. For example, `!==` gives `!=` followed by `=`. The grammar lists every operator and delimiter. Two slashes are two division tokens. Each unrecognized byte emits `Unexpected character.` at its one-byte span, is consumed, and scanning continues. Exactly one EOF token follows at `[size,size)`, even after errors.

Spans are zero-based half-open byte intervals in the original source. Lines and byte columns are one-based. LF starts a new line after itself, including in CRLF. EOF after LF starts an empty final line. Diagnostics use the Phase 1 renderer: line, colon, column, colon-space, message, newline, source line, newline, caret under the span start, newline. Tabs in the caret prefix are preserved.

## Phase 11 language extension

`and` and `or` are reserved Boolean infix operators, left associative. `or` has the lowest precedence, then `and`, then equality. Both operands are type checked. At runtime `false and rhs` and `true or rhs` skip the right operand entirely. The grammar below describes the baseline; in the extended grammar `expression = conjunction, { "or", conjunction }; conjunction = equality, { "and", equality };`.

## Grammar

Quoted strings denote tokens. Braces outside quotes denote repetition and brackets denote optional syntax.

```ebnf
program    = { statement }, [ expression ], EOF ;
statement  = "let", ID, "=", expression, ";"
           | ID, "=", expression, ";"
           | "print", expression, ";"
           | "if", "(", expression, ")", block, [ "else", block ]
           | "while", "(", expression, ")", block
           | block | expression, ";" ;
block      = "{", { statement }, "}" ;
expression = equality ;
equality   = relation, { ("==" | "!="), relation } ;
relation   = sum, { ("<" | "<=" | ">" | ">="), sum } ;
sum        = product, { ("+" | "-"), product } ;
product    = unary, { ("*" | "/" | "%"), unary } ;
unary      = ("-" | "!"), unary | primary ;
primary    = INTEGER | "true" | "false" | ID | "input" | "(", expression, ")" ;
```

Reading from equality down to primary gives increasing binding strength. Binary operators in each row group to the left. Prefix operators nest from the right. Only a final top-level expression may omit its semicolon. Newlines are whitespace. Assignment is a statement. In a REPL an open block still expecting its closing brace at EOF admits continuation. At final EOF an unfinished construct is a syntax error. An unexpected token already present is reported at that token.

## Values and execution

The two value types are signed 64-bit integer and Boolean. Values are copied on load and assignment. There are no implicit conversions. Evaluate a binary operator's left operand completely, then its right operand, then the operation. A fault stops evaluation immediately.

| Operator | Operand types | Result |
|---|---|---|
| Binary `+ - * / %`, unary `-` | Integer | Checked integer |
| `< <= > >=` | Two integers | Boolean |
| `== !=` | Two values of the same type | Boolean |
| `!` | Boolean | Boolean negation |

Source literal magnitudes up to 9223372036854775807 are valid. The magnitude 9223372036854775808 is permitted as the immediate digit-token operand of unary minus, producing the minimum integer. Whitespace between the tokens is allowed. Other out-of-range magnitudes are compile errors at the digits. Thus `--9223372036854775808` traps at the outer minus during execution.

Integer results must fit the inclusive range −2⁶³ through 2⁶³−1. Division truncates toward zero. Remainder equals dividend minus the mathematical product of truncated quotient and divisor, so `-7 % 3` yields `-1`. Check zero divisors first. Both division and remainder trap on the minimum integer paired with divisor −1, where the quotient overflows. Negating the minimum also traps. Comparisons can use the full range without arithmetic overflow.

A declaration fixes its type from its initializer. Resolve the initializer in the preceding lexical environment, then introduce the binding. A duplicate in the same scope, use of an undefined name, and assignment of a different type are compile errors. Entering braces introduces a scope. Lookup chooses the innermost visible declaration. A new declaration may shadow an outer one. Assignment evaluates its RHS and stores only on success. Top-level bindings persist between successful REPL submissions. A compile failure leaves the session untouched. On a runtime fault, completed stores, definitions, reads and writes stand; unexecuted declarations never become visible in subsequent submissions.

Conditions require Booleans. Check all branches and loop bodies before execution. Execute only the selected branch. A while tests its condition before each iteration, including the final false test. Each entry to the body establishes fresh block bindings.

## I/O, results and errors

Each evaluation of `input` consumes one line from stdin. Accept LF and CRLF and a nonempty final line without a terminator. Remove its terminator, trim ASCII spaces and tabs, then require an optional single sign followed by one or more decimal digits. Validate spelling before signed range. A blank line is malformed. EOF before any bytes for that read is a distinct error. Read once, with no implicit retry or prompt.

`print e;` evaluates once and writes decimal integer or lowercase Boolean followed by newline. An expression statement evaluates and discards its result, including any effects or faults. A trailing expression supplies a present VM result, including zero and false. Otherwise the result is absent. Both CLI modes display a present result once after explicit output. Output examples use logical LF newlines. Diagnostics go to stderr. A script fault has no final result; earlier output remains visible.

| Error | Detection point and message |
|---|---|
| Duplicate binding | Compile, redeclared name: `duplicate declaration` |
| Unknown binding | Compile, referenced name: `undefined variable` |
| Wrong operand, condition or assignment type | Compile, offending operator, condition or assignment target respectively: `type mismatch` |
| Invalid source magnitude | Compile, digit token: `integer literal out of range` |
| Arithmetic overflow | Runtime, operator: `integer overflow` |
| Zero divisor | Runtime, slash: `division by zero`; percent: `modulo by zero` |
| Bad integer spelling, out-of-range input, or EOF | Runtime, input keyword: `invalid integer input`, `integer input out of range`, or `unexpected end of input`, respectively |

## Functions

A top-level declaration `fn name(p1, p2) { statements }` introduces a function. Parameter lists and argument lists may be empty. Each parameter and return value is an integer. Function names occupy a separate namespace. Signatures are visible throughout the submission, allowing forward calls and mutual recursion. Duplicate functions, duplicate parameters, argument-count mismatches, and noninteger arguments or returns are compile errors. A function body resolves outer global names at its declaration. Nested function declarations and top-level explicit returns are compile errors.

Call expressions bind as primaries. Arguments evaluate in source order before control transfers. Parameters are fresh local bindings for each invocation. `return expression;` exits the innermost call; reaching the closing brace returns integer zero. Call depth exceeding 4096 traps at the call. A REPL session retains accepted function definitions for subsequent submissions and retains their source for diagnostics.

```text
fn factorial(n) {
    if (n < 2) { return 1; }
    return n * factorial(n - 1);
}
factorial(6)
```

The caller receives 720. Its pending multiplication operands survive recursive calls.

## Hand-evaluated acceptance cases

Here `""` denotes empty stdout and `\n` one newline. The VM result is separate from the CLI's final display.

| Source | Stdin | Calculation | Explicit stdout | VM result | Total CLI stdout |
|---|---|---|---|---|---|
| `10 - 3 * 2` | empty | 10 − 6 | `""` | 4 | `4\n` |
| `let x = 4; { let x = x + 1; print x; } x` | empty | inner reads outer 4, prints 5; outer remains 4 | `5\n` | 4 | `5\n4\n` |
| `let n = 0; while (0 < n) { print n; } print n;` | empty | first test false, final print runs | `0\n` | absent | `0\n` |
| `let n = input; print n; n + 1` | `41\n` | read 41 once, print it, return 42 | `41\n` | 42 | `41\n42\n` |

For `1 / 0`, stdout is empty, the result is absent, and exact stderr (including a final newline) is:

```text
1:3: division by zero
1 / 0
  ^
```

After a runtime error, the REPL retains completed global changes and functions declared before the failing top-level statement. A trap inside a function counts at its outermost call site for this purpose. A retained function must still resolve against the surviving globals and functions, including its transitive dependencies.
