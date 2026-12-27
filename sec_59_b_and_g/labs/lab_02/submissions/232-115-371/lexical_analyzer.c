#include <stdio.h>
#include <string.h>
#include <ctype.h>


static void emit(const char *text, const char *type) {
    printf("%s,%s\n", text, type);
}

static int is_keyword(const char *w) {
    return !strcmp(w, "int") || !strcmp(w, "if") || !strcmp(w, "else") ||
           !strcmp(w, "while") || !strcmp(w, "return");
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: lexical_analyzer input.c\n");
        return 2;
    }
    FILE *in = fopen(argv[1], "rb");
    if (in == NULL) {
        perror("input");
        return 2;
    }

    int c;
    while ((c = fgetc(in)) != EOF) {
        char s[200] = {0};
        int n = 0;

        if (isspace(c)) continue;

        
        if (isalpha(c) || c == '_') {
            while (c != EOF && (isalnum(c) || c == '_')) {
                if (n < 199) s[n++] = c;
                c = fgetc(in);
            }
            if (c != EOF) ungetc(c, in);
            emit(s, is_keyword(s) ? "KEYWORD" : "IDENTIFIER");
            continue;
        }

        
        if (isdigit(c)) {
            while (c != EOF && isdigit(c)) {
                if (n < 199) s[n++] = c;
                c = fgetc(in);
            }
            if (c != EOF) ungetc(c, in);
            emit(s, "INTEGER");
            continue;
        }

        int next = fgetc(in);   

        
        if (c == '/' && next == '/') {
            while ((c = fgetc(in)) != EOF && c != '\n') { }
            continue;
        }

        
        if (c == '/' && next == '*') {
            int prev = 0;
            while ((c = fgetc(in)) != EOF && !(prev == '*' && c == '/'))
                prev = c;
            if (c == EOF) {
                fprintf(stderr, "error: unclosed block comment\n");
                fclose(in);
                return 1;
            }
            continue;
        }

        s[0] = c;

        
        if ((next == '=' && (c == '=' || c == '!' || c == '<' || c == '>')) ||
            (c == '&' && next == '&') || (c == '|' && next == '|')) {
            s[1] = next;
            emit(s, (c == '&' || c == '|') ? "LOGICAL_OPERATOR"
                                           : "RELATIONAL_OPERATOR");
            continue;
        }

        if (next != EOF) ungetc(next, in);   

        if (c == '=') emit(s, "ASSIGNMENT_OPERATOR");
        else if (c && strchr("+-*/%", c)) emit(s, "ARITHMETIC_OPERATOR");
        else if (c == '<' || c == '>') emit(s, "RELATIONAL_OPERATOR");
        else if (c == '!') emit(s, "LOGICAL_OPERATOR");
        else if (c && strchr("(){}[];,", c)) emit(s, "DELIMITER");
        else emit(s, "UNKNOWN");
    }

    fclose(in);
    return 0;
}
