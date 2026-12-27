#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LEXEME 128

static void emit_token(const char *lexeme, const char *token_type)
{
    printf("%s,%s\n", lexeme, token_type);
}

static int is_identifier_start(int c)
{
    return (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z') ||
           c == '_';
}

static int is_identifier_part(int c)
{
    return is_identifier_start(c) || (c >= '0' && c <= '9');
}

static int is_keyword(const char *word)
{
    const char *keywords[] = {"int", "if", "else", "while", "return"};
    size_t count = sizeof(keywords) / sizeof(keywords[0]);

    for (size_t i = 0; i < count; i++) {
        if (strcmp(word, keywords[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

static void append_char(char *lexeme, int *length, int c)
{
    if (*length < MAX_LEXEME) {
        lexeme[*length] = (char)c;
        (*length)++;
        lexeme[*length] = '\0';
    }
}

static int skip_block_comment(FILE *input)
{
    int previous = 0;
    int current;

    while ((current = fgetc(input)) != EOF) {
        if (previous == '*' && current == '/') {
            return 1;
        }
        previous = current;
    }

    fprintf(stderr, "Error: unclosed block comment.\n");
    return 0;
}

int main(int argc, char *argv[])
{
    FILE *input;
    int c;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input-file>\n", argv[0]);
        return 1;
    }

    input = fopen(argv[1], "r");
    if (input == NULL) {
        fprintf(stderr, "Error: cannot open file '%s'.\n", argv[1]);
        return 1;
    }

    while ((c = fgetc(input)) != EOF) {
        char lexeme[MAX_LEXEME + 1] = "";
        int length = 0;
        int next;

        if (c == ' ' || c == '\t' || c == '\r' || c == '\n' ||
            c == '\v' || c == '\f') {
            continue;
        }

        if (is_identifier_start(c)) {
            append_char(lexeme, &length, c);

            while ((next = fgetc(input)) != EOF && is_identifier_part(next)) {
                append_char(lexeme, &length, next);
            }

            if (next != EOF) {
                ungetc(next, input);
            }

            emit_token(lexeme, is_keyword(lexeme) ? "KEYWORD" : "IDENTIFIER");
            continue;
        }

        if (c >= '0' && c <= '9') {
            append_char(lexeme, &length, c);

            while ((next = fgetc(input)) != EOF && next >= '0' && next <= '9') {
                append_char(lexeme, &length, next);
            }

            if (next != EOF) {
                ungetc(next, input);
            }

            emit_token(lexeme, "INTEGER");
            continue;
        }

        if (c == '/') {
            next = fgetc(input);

            if (next == '/') {
                while ((c = fgetc(input)) != EOF && c != '\n') {
                    /* Skip the rest of the line comment. */
                }
                continue;
            }

            if (next == '*') {
                if (!skip_block_comment(input)) {
                    fclose(input);
                    return 1;
                }
                continue;
            }

            if (next != EOF) {
                ungetc(next, input);
            }

            emit_token("/", "ARITHMETIC_OPERATOR");
            continue;
        }

        if (c == '=' || c == '!' || c == '<' || c == '>' ||
            c == '&' || c == '|') {
            next = fgetc(input);

            if ((c == '=' && next == '=') ||
                (c == '!' && next == '=') ||
                (c == '<' && next == '=') ||
                (c == '>' && next == '=') ||
                (c == '&' && next == '&') ||
                (c == '|' && next == '|')) {
                lexeme[0] = (char)c;
                lexeme[1] = (char)next;
                lexeme[2] = '\0';

                if (c == '&' || c == '|') {
                    emit_token(lexeme, "LOGICAL_OPERATOR");
                } else {
                    emit_token(lexeme, "RELATIONAL_OPERATOR");
                }
                continue;
            }

            if (next != EOF) {
                ungetc(next, input);
            }

            lexeme[0] = (char)c;
            lexeme[1] = '\0';

            if (c == '=') {
                emit_token(lexeme, "ASSIGNMENT_OPERATOR");
            } else if (c == '!') {
                emit_token(lexeme, "LOGICAL_OPERATOR");
            } else if (c == '<' || c == '>') {
                emit_token(lexeme, "RELATIONAL_OPERATOR");
            } else {
                emit_token(lexeme, "UNKNOWN");
            }
            continue;
        }

        lexeme[0] = (char)c;
        lexeme[1] = '\0';

        if (c == '+' || c == '-' || c == '*' || c == '%') {
            emit_token(lexeme, "ARITHMETIC_OPERATOR");
        } else if (c == '(' || c == ')' || c == '{' || c == '}' ||
                   c == '[' || c == ']' || c == ';' || c == ',') {
            emit_token(lexeme, "DELIMITER");
        } else {
            emit_token(lexeme, "UNKNOWN");
        }
    }

    fclose(input);
    return 0;
}
