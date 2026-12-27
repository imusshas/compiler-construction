#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LEXEME 128

int is_keyword(const char *word) {
    const char *keywords[] = {"int", "if", "else", "while", "return"};
    int count = sizeof(keywords) / sizeof(keywords[0]);

    for (int i = 0; i < count; i++) {
        if (strcmp(word, keywords[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

void print_token(const char *lexeme, const char *token) {
    printf("%s,%s\n", lexeme, token);
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: lexical_analyzer input.c\n");
        return 2;
    }

    FILE *input = fopen(argv[1], "rb");

    if (input == NULL) {
        perror("input");
        return 2;
    }

    int ch;
    char lexeme[MAX_LEXEME + 1];

    while ((ch = fgetc(input)) != EOF) {

        if (isspace((unsigned char)ch)) {
            continue;
        }

        /* Skip single-line and multi-line comments */
        if (ch == '/') {
            int next = fgetc(input);

            if (next == '/') {
                while ((ch = fgetc(input)) != EOF && ch != '\n') {
                    /* Skip comment */
                }
                continue;
            }

            if (next == '*') {
                int previous = 0;
                int closed = 0;

                while ((ch = fgetc(input)) != EOF) {
                    if (previous == '*' && ch == '/') {
                        closed = 1;
                        break;
                    }
                    previous = ch;
                }

                if (!closed) {
                    fprintf(stderr, "Error: unclosed block comment\n");
                    fclose(input);
                    return 1;
                }
                continue;
            }

            if (next != EOF) {
                ungetc(next, input);
            }

            print_token("/", "ARITHMETIC_OPERATOR");
            continue;
        }

        /* Identify keywords and identifiers */
        if (isalpha((unsigned char)ch) || ch == '_') {
            int i = 0;
            lexeme[i++] = (char)ch;

            while ((ch = fgetc(input)) != EOF &&
                   (isalnum((unsigned char)ch) || ch == '_')) {
                if (i >= MAX_LEXEME) {
                    fprintf(stderr, "Error: lexeme exceeds 128 characters\n");
                    fclose(input);
                    return 1;
                }
                lexeme[i++] = (char)ch;
            }

            if (ch != EOF) {
                ungetc(ch, input);
            }

            lexeme[i] = '\0';

            if (is_keyword(lexeme)) {
                print_token(lexeme, "KEYWORD");
            } else {
                print_token(lexeme, "IDENTIFIER");
            }
            continue;
        }

        /* Identify integer numbers */
        if (isdigit((unsigned char)ch)) {
            int i = 0;
            lexeme[i++] = (char)ch;

            while ((ch = fgetc(input)) != EOF &&
                   isdigit((unsigned char)ch)) {
                if (i >= MAX_LEXEME) {
                    fprintf(stderr, "Error: lexeme exceeds 128 characters\n");
                    fclose(input);
                    return 1;
                }
                lexeme[i++] = (char)ch;
            }

            if (ch != EOF) {
                ungetc(ch, input);
            }

            lexeme[i] = '\0';
            print_token(lexeme, "INTEGER");
            continue;
        }

        /* Identify operators */
        if (ch == '=' || ch == '!' || ch == '<' || ch == '>') {
            int next = fgetc(input);

            if (next == '=') {
                lexeme[0] = (char)ch;
                lexeme[1] = '=';
                lexeme[2] = '\0';

                if (ch == '=') {
                    print_token(lexeme, "RELATIONAL_OPERATOR");
                } else {
                    print_token(lexeme, "RELATIONAL_OPERATOR");
                }
            } else {
                if (next != EOF) {
                    ungetc(next, input);
                }

                lexeme[0] = (char)ch;
                lexeme[1] = '\0';

                if (ch == '=') {
                    print_token(lexeme, "ASSIGNMENT_OPERATOR");
                } else if (ch == '!') {
                    print_token(lexeme, "LOGICAL_OPERATOR");
                } else {
                    print_token(lexeme, "RELATIONAL_OPERATOR");
                }
            }
            continue;
        }

        if (ch == '&' || ch == '|') {
            int next = fgetc(input);

            if (next == ch) {
                lexeme[0] = (char)ch;
                lexeme[1] = (char)next;
                lexeme[2] = '\0';
                print_token(lexeme, "LOGICAL_OPERATOR");
            } else {
                if (next != EOF) {
                    ungetc(next, input);
                }

                lexeme[0] = (char)ch;
                lexeme[1] = '\0';
                print_token(lexeme, "UNKNOWN");
            }
            continue;
        }

        /* Arithmetic operators */
        if (ch == '+' || ch == '-' || ch == '*' || ch == '%') {
            lexeme[0] = (char)ch;
            lexeme[1] = '\0';
            print_token(lexeme, "ARITHMETIC_OPERATOR");
            continue;
        }

        /* Delimiters */
        if (strchr("(){}[];,", ch) != NULL) {
            lexeme[0] = (char)ch;
            lexeme[1] = '\0';
            print_token(lexeme, "DELIMITER");
            continue;
        }

        /* Any other non-whitespace character */
        lexeme[0] = (char)ch;
        lexeme[1] = '\0';
        print_token(lexeme, "UNKNOWN");
    }

    fclose(input);
    return 0;
}