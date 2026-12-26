#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

void emit(const char *lexeme, const char *token) {
    printf("%s,%s\n", lexeme, token);
}

int is_keyword(const char *s) {
    return strcmp(s, "int") == 0 ||
           strcmp(s, "if") == 0 ||
           strcmp(s, "else") == 0 ||
           strcmp(s, "while") == 0 ||
           strcmp(s, "return") == 0;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s input.c\n", argv[0]);
        return 1;
    }

    FILE *fp = fopen(argv[1], "r");
    if (fp == NULL) {
        perror("Cannot open input file");
        return 1;
    }

    int c;
    while ((c = fgetc(fp)) != EOF) {
        if (isspace((unsigned char)c))
            continue;

        if (isalpha((unsigned char)c) || c == '_' ||
            isdigit((unsigned char)c)) {
            int number = isdigit((unsigned char)c);
            size_t size = 32, n = 0;
            char *s = malloc(size);
            if (!s) {
                fclose(fp);
                return 1;
            }

            do {
                if (n + 1 >= size) {
                    size *= 2;
                    char *tmp = realloc(s, size);
                    if (!tmp) {
                        free(s);
                        fclose(fp);
                        return 1;
                    }
                    s = tmp;
                }
                s[n++] = (char)c;
                c = fgetc(fp);
            } while (c != EOF &&
                     (number ? isdigit((unsigned char)c) :
                      (isalnum((unsigned char)c) || c == '_')));

            s[n] = '\0';
            if (c != EOF)
                ungetc(c, fp);

            if (number)
                emit(s, "INTEGER");
            else if (is_keyword(s))
                emit(s, "KEYWORD");
            else
                emit(s, "IDENTIFIER");

            free(s);
            continue;
        }

        int next = fgetc(fp);
        if (c == '/' && next == '/') {
            while ((c = fgetc(fp)) != EOF && c != '\n') {}
            continue;
        }

        if (c == '/' && next == '*') {
            int prev = 0, closed = 0;
            while ((c = fgetc(fp)) != EOF) {
                if (prev == '*' && c == '/') {
                    closed = 1;
                    break;
                }
                prev = c;
            }
            if (!closed) {
                fprintf(stderr, "Unclosed block comment\n");
                fclose(fp);
                return 1;
            }
            continue;
        }

        char s[3] = {(char)c, '\0', '\0'};
        if (((c == '=' || c == '!' || c == '<' || c == '>') &&
             next == '=') ||
            (c == '&' && next == '&') ||
            (c == '|' && next == '|')) {
            s[1] = (char)next;
            if (c == '&' || c == '|')
                emit(s, "LOGICAL_OPERATOR");
            else
                emit(s, "RELATIONAL_OPERATOR");
            continue;
        }

        if (next != EOF)
            ungetc(next, fp);

        if (c == '=')
            emit(s, "ASSIGNMENT_OPERATOR");
        else if (strchr("+-*/%", c))
            emit(s, "ARITHMETIC_OPERATOR");
        else if (strchr("<>", c))
            emit(s, "RELATIONAL_OPERATOR");
        else if (c == '!')
            emit(s, "LOGICAL_OPERATOR");
        else if (strchr("(){}[];,", c))
            emit(s, "DELIMITER");
        else
            emit(s, "UNKNOWN");
    }

    if (ferror(fp)) {
        fprintf(stderr, "Error reading input file\n");
        fclose(fp);
        return 1;
    }
    fclose(fp);
    return 0;
}