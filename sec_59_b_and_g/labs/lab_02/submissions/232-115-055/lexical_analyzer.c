#include <stdio.h>
#include <string.h>
#include <ctype.h>

/* print one line: lexeme,TOKEN */
void print_token(const char *lexeme, const char *token) {
    printf("%s,%s\n", lexeme, token);
}

int is_keyword(const char *word) {
    return strcmp(word, "int") == 0 || strcmp(word, "if") == 0 ||
           strcmp(word, "else") == 0 || strcmp(word, "while") == 0 ||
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

    int c;    /* int, so that EOF can be detected */
    while ((c = fgetc(input)) != EOF) {
        char word[200];
        int n = 0;

        /* 1. whitespace */
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            continue;
        }

        /* 2. identifier or keyword */
        if (isalpha(c) || c == '_') {
            while (isalnum(c) || c == '_') {
                word[n++] = c;
                c = fgetc(input);
            }
            word[n] = '\0';
            ungetc(c, input);    /* give back the extra character */
            if (is_keyword(word))
                print_token(word, "KEYWORD");
            else
                print_token(word, "IDENTIFIER");
            continue;
        }

        /* 3. integer */
        if (isdigit(c)) {
            while (isdigit(c)) {
                word[n++] = c;
                c = fgetc(input);
            }
            word[n] = '\0';
            ungetc(c, input);
            print_token(word, "INTEGER");
            continue;
        }

        /* look at the next character */
        int next = fgetc(input);

        /* 4. line comment */
        if (c == '/' && next == '/') {
            while (c != '\n' && c != EOF) {
                c = fgetc(input);
            }
            continue;
        }

        /* 5. block comment */
        if (c == '/' && next == '*') {
            int previous = 0;
            c = fgetc(input);
            while (c != EOF && !(previous == '*' && c == '/')) {
                previous = c;
                c = fgetc(input);
            }
            if (c == EOF) {
                fprintf(stderr, "error: unclosed block comment\n");
                fclose(input);
                return 1;
            }
            continue;
        }

        /* 6. two-character operators */
        if ((c == '=' || c == '!' || c == '<' || c == '>') && next == '=') {
            word[0] = c;
            word[1] = next;
            word[2] = '\0';
            print_token(word, "RELATIONAL_OPERATOR");
            continue;
        }
        if ((c == '&' && next == '&') || (c == '|' && next == '|')) {
            word[0] = c;
            word[1] = next;
            word[2] = '\0';
            print_token(word, "LOGICAL_OPERATOR");
            continue;
        }

        /* 7. single character */
        ungetc(next, input);    /* next was not used */
        word[0] = c;
        word[1] = '\0';

        if (c == '=')
            print_token(word, "ASSIGNMENT_OPERATOR");
        else if (c == '+' || c == '-' || c == '*' || c == '/' || c == '%')
            print_token(word, "ARITHMETIC_OPERATOR");
        else if (c == '<' || c == '>')
            print_token(word, "RELATIONAL_OPERATOR");
        else if (c == '!')
            print_token(word, "LOGICAL_OPERATOR");
        else if (is_delimiter(c))
            print_token(word, "DELIMITER");
        else
            print_token(word, "UNKNOWN");
    }

    fclose(input);
    return 0;
}
