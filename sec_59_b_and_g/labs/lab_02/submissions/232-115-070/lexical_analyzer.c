#include <stdio.h>
#include <ctype.h>
#include <string.h>

#define MAX_LEXEME 129

int is_keyword(const char *word) {
    return strcmp(word, "int") == 0 ||
           strcmp(word, "if") == 0 ||
           strcmp(word, "else") == 0 ||
           strcmp(word, "while") == 0 ||
           strcmp(word, "return") == 0;
}

int is_delimiter(int c) {
    return c == '(' || c == ')' || c == '{' || c == '}' ||
           c == '[' || c == ']' || c == ';' || c == ',';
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

    int c;
    while ((c = fgetc(input)) != EOF) {
        if (isspace(c)) {
            continue;
        }

        if (isalpha(c) || c == '_') {
            char lexeme[MAX_LEXEME];
            int i = 0;
            lexeme[i++] = (char)c;

            int next;
            while ((next = fgetc(input)) != EOF && (isalnum(next) || next == '_')) {
                if (i < MAX_LEXEME - 1) {
                    lexeme[i++] = (char)next;
                }
            }
            lexeme[i] = '\0';

            if (next != EOF) {
                ungetc(next, input);
            }

            if (is_keyword(lexeme)) {
                printf("%s,KEYWORD\n", lexeme);
            } else {
                printf("%s,IDENTIFIER\n", lexeme);
            }
        }
        else if (isdigit(c)) {
            char lexeme[MAX_LEXEME];
            int i = 0;
            lexeme[i++] = (char)c;

            int next;
            while ((next = fgetc(input)) != EOF && isdigit(next)) {
                if (i < MAX_LEXEME - 1) {
                    lexeme[i++] = (char)next;
                }
            }
            lexeme[i] = '\0';

            if (next != EOF) {
                ungetc(next, input);
            }

            printf("%s,INTEGER\n", lexeme);
        }
        else if (c == '/') {
            int next = fgetc(input);
            if (next == '/') {
                while ((c = fgetc(input)) != EOF && c != '\n') {
                    ;
                }
            } else if (next == '*') {
                int closed = 0;
                int prev = 0;
                while ((c = fgetc(input)) != EOF) {
                    if (prev == '*' && c == '/') {
                        closed = 1;
                        break;
                    }
                    prev = c;
                }
                if (!closed) {
                    fprintf(stderr, "Error: Unclosed block comment\n");
                    fclose(input);
                    return 1;
                }
            } else {
                if (next != EOF) {
                    ungetc(next, input);
                }
                printf("/,ARITHMETIC_OPERATOR\n");
            }
        }
        else if (c == '=') {
            int next = fgetc(input);
            if (next == '=') {
                printf("==,RELATIONAL_OPERATOR\n");
            } else {
                if (next != EOF) ungetc(next, input);
                printf("=,ASSIGNMENT_OPERATOR\n");
            }
        }
        else if (c == '!') {
            int next = fgetc(input);
            if (next == '=') {
                printf("!=,RELATIONAL_OPERATOR\n");
            } else {
                if (next != EOF) ungetc(next, input);
                printf("!,LOGICAL_OPERATOR\n");
            }
        }
        else if (c == '<') {
            int next = fgetc(input);
            if (next == '=') {
                printf("<=,RELATIONAL_OPERATOR\n");
            } else {
                if (next != EOF) ungetc(next, input);
                printf("<,RELATIONAL_OPERATOR\n");
            }
        }
        else if (c == '>') {
            int next = fgetc(input);
            if (next == '=') {
                printf(">=,RELATIONAL_OPERATOR\n");
            } else {
                if (next != EOF) ungetc(next, input);
                printf(">,RELATIONAL_OPERATOR\n");
            }
        }
        else if (c == '&') {
            int next = fgetc(input);
            if (next == '&') {
                printf("&&,LOGICAL_OPERATOR\n");
            } else {
                if (next != EOF) ungetc(next, input);
                printf("&,UNKNOWN\n");
            }
        }
        else if (c == '|') {
            int next = fgetc(input);
            if (next == '|') {
                printf("||,LOGICAL_OPERATOR\n");
            } else {
                if (next != EOF) ungetc(next, input);
                printf("|,UNKNOWN\n");
            }
        }
        else if (c == '+' || c == '-' || c == '*' || c == '%') {
            printf("%c,ARITHMETIC_OPERATOR\n", c);
        }
        else if (is_delimiter(c)) {
            printf("%c,DELIMITER\n", c);
        }
        else {
            printf("%c,UNKNOWN\n", c);
        }
    }

    fclose(input);
    return 0;
}