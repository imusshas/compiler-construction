# Configuration

`%option` - Flex directive to enable or disable certain features of the generated scanner.

---

| Option            | Meaning                                                        |
| ----------------- | -------------------------------------------------------------- |
| noyywrap          | Tells Flex not to call yywrap() when the input ends.           |
| yylineno          | Automatically tracks the current line number using yylineno.   |
| noinput           | Disables the input() helper function because we don't need it. |
| nounput           | Disables the unput() helper function because we don't need it. |
| never-interactive | Tells Flex to treat input as non-interactive (such as a file). |

---

## `yywrap()`

- Flex calls yywrap() at the end of input to give the programmer an opportunity to continue lexical analysis using another input source.
- If no more input is there then yywrap() returns 1.
- If there are existing input(s) then yywrap() returns 0. The programmer must arrange for another input source, usually by changing `yyin`.

## input()

Read the next character.

## unput()

Push a character back to be read again.
