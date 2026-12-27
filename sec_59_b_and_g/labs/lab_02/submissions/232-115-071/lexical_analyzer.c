#include <ctype.h>
#include <stdio.h>
#include <string.h>

static void print_token(const char *lexeme, const char *type) {
    printf("%s,%s\n", lexeme, type);
}

static int is_keyword(const char *word) {
    const char *keywords[] = {"int", "if", "else", "while", "return"};
    for (int i = 0; i < 5; i++) {
        if (strcmp(word, keywords[i]) == 0) return 1;
    }
    return 0;
}

/* Skips a block comment. Returns 0 if it is never closed. */
static int skip_block_comment(FILE *input) {
    int c, previous = 0;
    while ((c = fgetc(input)) != EOF) {
        if (previous == '*' && c == '/') return 1;
        previous = c;
    }
    return 0;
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
        if (isspace(c)) continue;

        /* identifiers and keywords */
        if (isalpha(c) || c == '_') {
            char word[129];
            int n = 0;
            while (c != EOF && (isalnum(c) || c == '_')) {
                if (n < 128) word[n++] = (char)c;
                c = fgetc(input);
            }
            word[n] = '\0';
            if (c != EOF) ungetc(c, input);
            print_token(word, is_keyword(word) ? "KEYWORD" : "IDENTIFIER");
            continue;
        }

        /* integers */
        if (isdigit(c)) {
            char number[129];
            int n = 0;
            while (c != EOF && isdigit(c)) {
                if (n < 128) number[n++] = (char)c;
                c = fgetc(input);
            }
            number[n] = '\0';
            if (c != EOF) ungetc(c, input);
            print_token(number, "INTEGER");
            continue;
        }

        int next = fgetc(input);   /* look-ahead */

        /* comments */
        if (c == '/' && next == '/') {
            while ((c = fgetc(input)) != EOF && c != '\n') {
            }
            continue;
        }
        if (c == '/' && next == '*') {
            if (!skip_block_comment(input)) {
                fprintf(stderr, "error: unclosed block comment\n");
                fclose(input);
                return 1;
            }
            continue;
        }

        /* two-character operators */
        if (next == '=' && (c == '=' || c == '!' || c == '<' || c == '>')) {
            char op[3] = {(char)c, '=', '\0'};
            print_token(op, "RELATIONAL_OPERATOR");
            continue;
        }
        if ((c == '&' && next == '&') || (c == '|' && next == '|')) {
            char op[3] = {(char)c, (char)c, '\0'};
            print_token(op, "LOGICAL_OPERATOR");
            continue;
        }

        /* the look-ahead was not used, so put it back */
        if (next != EOF) ungetc(next, input);

        const char *type = "UNKNOWN";
        if (c != '\0') {
            if (c == '=') type = "ASSIGNMENT_OPERATOR";
            else if (strchr("+-*/%", c)) type = "ARITHMETIC_OPERATOR";
            else if (strchr("<>", c)) type = "RELATIONAL_OPERATOR";
            else if (c == '!') type = "LOGICAL_OPERATOR";
            else if (strchr("(){}[];,", c)) type = "DELIMITER";
        }
        printf("%c,%s\n", c, type);
    }

    fclose(input);
    return 0;
}
