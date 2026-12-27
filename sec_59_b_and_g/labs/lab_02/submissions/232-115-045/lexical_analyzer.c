
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

int is_letter(int c) {
    return (c >= 'a' && c <= 'z') ||
           (c >= 'A' && c <= 'Z') || c == '_';
}

int is_digit(int c) {
    return c >= '0' && c <= '9';
}

int is_keyword(const char *s) {
    const char *keywords[] = {
        "int", "if", "else", "while", "return"
    };

    for (int i = 0; i < 5; i++) {
        if (strcmp(s, keywords[i]) == 0)
            return 1;
    }
    return 0;
}

void print_token(const char *lexeme, const char *type) {
    printf("%s,%s\n", lexeme, type);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <filename>\n", argv[0]);
        return 1;
    }

    FILE *fp = fopen(argv[1], "r");

    if (fp == NULL) {
        perror("Error opening file");
        return 1;
    }

    int c, next;
    char lexeme[130];

    while ((c = fgetc(fp)) != EOF) {

        if (isspace((unsigned char)c))
            continue;

        /* Keywords and identifiers */
        if (is_letter(c)) {
            int i = 0;
            lexeme[i++] = (char)c;

            while ((c = fgetc(fp)) != EOF &&
                   (is_letter(c) || is_digit(c))) {
                if (i < 128)
                    lexeme[i++] = (char)c;
            }

            if (c != EOF)
                ungetc(c, fp);

            lexeme[i] = '\0';

            if (is_keyword(lexeme))
                print_token(lexeme, "KEYWORD");
            else
                print_token(lexeme, "IDENTIFIER");

            continue;
        }

        /* Integer numbers */
        if (is_digit(c)) {
            int i = 0;
            lexeme[i++] = (char)c;

            while ((c = fgetc(fp)) != EOF && is_digit(c)) {
                if (i < 128)
                    lexeme[i++] = (char)c;
            }

            if (c != EOF)
                ungetc(c, fp);

            lexeme[i] = '\0';
            print_token(lexeme, "INTEGER");
            continue;
        }

        /* Comments and division operator */
        if (c == '/') {
            next = fgetc(fp);

            if (next == '/') {
                while ((c = fgetc(fp)) != EOF && c != '\n')
                    ;
                continue;
            }

            if (next == '*') {
                int previous = 0;
                int closed = 0;

                while ((c = fgetc(fp)) != EOF) {
                    if (previous == '*' && c == '/') {
                        closed = 1;
                        break;
                    }
                    previous = c;
                }

                if (!closed) {
                    fprintf(stderr,
                            "Error: unclosed block comment\n");
                    fclose(fp);
                    return 1;
                }
                continue;
            }

            if (next != EOF)
                ungetc(next, fp);

            print_token("/", "ARITHMETIC_OPERATOR");
            continue;
        }

        /* Assignment and relational operators */
        if (c == '=' || c == '<' || c == '>' || c == '!') {
            next = fgetc(fp);

            if (next == '=') {
                lexeme[0] = (char)c;
                lexeme[1] = '=';
                lexeme[2] = '\0';
                print_token(lexeme, "RELATIONAL_OPERATOR");
            } else {
                if (next != EOF)
                    ungetc(next, fp);

                lexeme[0] = (char)c;
                lexeme[1] = '\0';

                if (c == '=')
                    print_token(lexeme, "ASSIGNMENT_OPERATOR");
                else if (c == '!')
                    print_token(lexeme, "LOGICAL_OPERATOR");
                else
                    print_token(lexeme, "RELATIONAL_OPERATOR");
            }
            continue;
        }

        /* Logical operators */
        if (c == '&' || c == '|') {
            next = fgetc(fp);

            if (next == c) {
                lexeme[0] = (char)c;
                lexeme[1] = (char)c;
                lexeme[2] = '\0';
                print_token(lexeme, "LOGICAL_OPERATOR");
            } else {
                if (next != EOF)
                    ungetc(next, fp);

                lexeme[0] = (char)c;
                lexeme[1] = '\0';
                print_token(lexeme, "UNKNOWN");
            }
            continue;
        }

        /* Arithmetic operators */
        if (c == '+' || c == '-' || c == '*' || c == '%') {
            lexeme[0] = (char)c;
            lexeme[1] = '\0';
            print_token(lexeme, "ARITHMETIC_OPERATOR");
            continue;
        }

        /* Delimiters */
        if (strchr("(){}[],;", c) != NULL && c != '\0') {
            lexeme[0] = (char)c;
            lexeme[1] = '\0';
            print_token(lexeme, "DELIMITER");
            continue;
        }

        /* Unknown characters */
        if (c >= 0 && c <= 127) {
            lexeme[0] = (char)c;
            lexeme[1] = '\0';
            print_token(lexeme, "UNKNOWN");
        }
    }

    if (ferror(fp)) {
        fprintf(stderr, "Error reading file\n");
        fclose(fp);
        return 1;
    }

    fclose(fp);
    return 0;
}
