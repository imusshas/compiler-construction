#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LEXEME_LEN 256

static int is_keyword(const char *lexeme) {
    return strcmp(lexeme, "int") == 0 ||
           strcmp(lexeme, "if") == 0 ||
           strcmp(lexeme, "else") == 0 ||
           strcmp(lexeme, "while") == 0 ||
           strcmp(lexeme, "return") == 0;
}

static int is_delimiter(int ch) {
    return ch == '(' || ch == ')' ||
           ch == '{' || ch == '}' ||
           ch == '[' || ch == ']' ||
           ch == ';' || ch == ',';
}

static void emit_token(const char *lexeme, const char *token_type) {
    printf("%s,%s\n", lexeme, token_type);
}

static void emit_char_token(int ch, const char *token_type) {
    printf("%c,%s\n", (char)ch, token_type);
}

static void unget_if_needed(int ch, FILE *fp) {
    if (ch != EOF) {
        ungetc(ch, fp);
    }
}

static int skip_block_comment(FILE *fp) {
    int ch;
    while ((ch = fgetc(fp)) != EOF) {
        if (ch == '*') {
            int next = fgetc(fp);
            if (next == '/') {
                return 0;
            }
            if (next == EOF) {
                break;
            }
            ungetc(next, fp);
        }
    }
    fprintf(stderr, "Error: unclosed block comment\n");
    return 1;
}

static void skip_line_comment(FILE *fp) {
    int ch;
    while ((ch = fgetc(fp)) != EOF) {
        if (ch == '\n') {
            break;
        }
    }
}

static int scan_stream(FILE *fp) {
    int ch;

    while ((ch = fgetc(fp)) != EOF) {
        if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') {
            continue;
        }

        if (isalpha((unsigned char)ch) || ch == '_') {
            char buf[MAX_LEXEME_LEN];
            size_t len = 0;

            buf[len++] = (char)ch;
            while ((ch = fgetc(fp)) != EOF &&
                   (isalnum((unsigned char)ch) || ch == '_')) {
                if (len + 1 < MAX_LEXEME_LEN) {
                    buf[len++] = (char)ch;
                }
            }
            buf[len] = '\0';
            unget_if_needed(ch, fp);

            if (is_keyword(buf)) {
                emit_token(buf, "KEYWORD");
            } else {
                emit_token(buf, "IDENTIFIER");
            }
            continue;
        }

        if (isdigit((unsigned char)ch)) {
            char buf[MAX_LEXEME_LEN];
            size_t len = 0;

            buf[len++] = (char)ch;
            while ((ch = fgetc(fp)) != EOF && isdigit((unsigned char)ch)) {
                if (len + 1 < MAX_LEXEME_LEN) {
                    buf[len++] = (char)ch;
                }
            }
            buf[len] = '\0';
            unget_if_needed(ch, fp);

            emit_token(buf, "INTEGER");
            continue;
        }

        if (ch == '/') {
            int next = fgetc(fp);
            if (next == '/') {
                skip_line_comment(fp);
            } else if (next == '*') {
                if (skip_block_comment(fp) != 0) {
                    return 1;
                }
            } else {
                unget_if_needed(next, fp);
                emit_token("/", "ARITHMETIC_OPERATOR");
            }
            continue;
        }

        if (ch == '=') {
            int next = fgetc(fp);
            if (next == '=') {
                emit_token("==", "RELATIONAL_OPERATOR");
            } else {
                unget_if_needed(next, fp);
                emit_token("=", "ASSIGNMENT_OPERATOR");
            }
            continue;
        }

        if (ch == '!') {
            int next = fgetc(fp);
            if (next == '=') {
                emit_token("!=", "RELATIONAL_OPERATOR");
            } else {
                unget_if_needed(next, fp);
                emit_token("!", "LOGICAL_OPERATOR");
            }
            continue;
        }

        if (ch == '<') {
            int next = fgetc(fp);
            if (next == '=') {
                emit_token("<=", "RELATIONAL_OPERATOR");
            } else {
                unget_if_needed(next, fp);
                emit_token("<", "RELATIONAL_OPERATOR");
            }
            continue;
        }

        if (ch == '>') {
            int next = fgetc(fp);
            if (next == '=') {
                emit_token(">=", "RELATIONAL_OPERATOR");
            } else {
                unget_if_needed(next, fp);
                emit_token(">", "RELATIONAL_OPERATOR");
            }
            continue;
        }

        if (ch == '&') {
            int next = fgetc(fp);
            if (next == '&') {
                emit_token("&&", "LOGICAL_OPERATOR");
            } else {
                unget_if_needed(next, fp);
                emit_token("&", "UNKNOWN");
            }
            continue;
        }

        if (ch == '|') {
            int next = fgetc(fp);
            if (next == '|') {
                emit_token("||", "LOGICAL_OPERATOR");
            } else {
                unget_if_needed(next, fp);
                emit_token("|", "UNKNOWN");
            }
            continue;
        }

        if (ch == '+' || ch == '-' || ch == '*' || ch == '%') {
            emit_char_token(ch, "ARITHMETIC_OPERATOR");
            continue;
        }

        if (is_delimiter(ch)) {
            emit_char_token(ch, "DELIMITER");
            continue;
        }

        emit_char_token(ch, "UNKNOWN");
    }

    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input_file>\n", argc > 0 ? argv[0] : "lexical_analyzer");
        return 1;
    }

    FILE *fp = fopen(argv[1], "rb");
    if (fp == NULL) {
        perror(argv[1]);
        return 1;
    }

    int status = scan_stream(fp);
    fclose(fp);
    return status;
}
