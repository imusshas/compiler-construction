/* Lab 02: implement the section manual's lexical contract.
   Read argv[1] with fopen/fgetc. Do not hard-code public.c or its token list.
   You may add helper functions. */
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int is_keyword(const char *s) {
    static const char *keywords[] = {
        "auto", "break", "case", "char", "const", "continue", "default", "do",
        "double", "else", "enum", "extern", "float", "for", "goto", "if",
        "inline", "int", "long", "register", "restrict", "return", "short",
        "signed", "sizeof", "static", "struct", "switch", "typedef", "union",
        "unsigned", "void", "volatile", "while", "_Alignas", "_Alignof",
        "_Atomic", "_Bool", "_Complex", "_Generic", "_Imaginary", "_Noreturn",
        "_Static_assert", "_Thread_local"
    };
    size_t n = sizeof(keywords) / sizeof(keywords[0]);
    for (size_t i = 0; i < n; i++) {
        if (strcmp(s, keywords[i]) == 0) return 1;
    }
    return 0;
}

static void emit_token(const char *lexeme, const char *type) {
    printf("%s,%s\n", lexeme, type);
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
    while ((ch = fgetc(input)) != EOF) {
        if (isspace((unsigned char)ch)) {
            continue;
        }

        if (ch == '/') {
            int next = fgetc(input);
            if (next == '/') {
                while ((ch = fgetc(input)) != EOF && ch != '\n') {}
                continue;
            }
            if (next == '*') {
                int prev = 0;
                while ((ch = fgetc(input)) != EOF) {
                    if (prev == '*' && ch == '/') break;
                    prev = ch;
                }
                continue;
            }
            if (next == '=') {
                emit_token("/=", "ASSIGN_OP");
            } else {
                if (next != EOF) ungetc(next, input);
                emit_token("/", "DIV");
            }
            continue;
        }

        if (ch == '#') {
            char buf[512];
            size_t len = 0;
            buf[len++] = (char)ch;
            while ((ch = fgetc(input)) != EOF && ch != '\n') {
                if (ch == '\\') {
                    int nl = fgetc(input);
                    if (nl == '\r') {
                        int nl2 = fgetc(input);
                        if (nl2 != '\n' && nl2 != EOF) ungetc(nl2, input);
                    }
                    continue;
                }
                if (len + 1 < sizeof(buf)) buf[len++] = (char)ch;
            }
            buf[len] = '\0';
            emit_token(buf, "PREPROCESSOR");
            continue;
        }

        if (isalpha((unsigned char)ch) || ch == '_') {
            char buf[256];
            size_t len = 0;
            buf[len++] = (char)ch;
            while ((ch = fgetc(input)) != EOF && (isalnum((unsigned char)ch) || ch == '_')) {
                if (len + 1 < sizeof(buf)) buf[len++] = (char)ch;
            }
            buf[len] = '\0';
            if (ch != EOF) ungetc(ch, input);
            emit_token(buf, is_keyword(buf) ? "KEYWORD" : "IDENTIFIER");
            continue;
        }

        if (isdigit((unsigned char)ch)) {
            char buf[128];
            size_t len = 0;
            int is_float = 0;
            buf[len++] = (char)ch;
            while ((ch = fgetc(input)) != EOF) {
                if (isdigit((unsigned char)ch) || (ch >= 'a' && ch <= 'f') ||
                    (ch >= 'A' && ch <= 'F') || ch == 'x' || ch == 'X' ||
                    ch == 'u' || ch == 'U' || ch == 'l' || ch == 'L') {
                    if (len + 1 < sizeof(buf)) buf[len++] = (char)ch;
                } else if (ch == '.' && !is_float) {
                    is_float = 1;
                    if (len + 1 < sizeof(buf)) buf[len++] = (char)ch;
                } else if ((ch == 'e' || ch == 'E') && len > 0) {
                    is_float = 1;
                    if (len + 1 < sizeof(buf)) buf[len++] = (char)ch;
                    int sign = fgetc(input);
                    if (sign == '+' || sign == '-') {
                        if (len + 1 < sizeof(buf)) buf[len++] = (char)sign;
                    } else if (sign != EOF) {
                        ungetc(sign, input);
                    }
                } else {
                    ungetc(ch, input);
                    break;
                }
            }
            buf[len] = '\0';
            emit_token(buf, is_float ? "FLOAT_LITERAL" : "INT_LITERAL");
            continue;
        }

        if (ch == '"') {
            char buf[1024];
            size_t len = 0;
            buf[len++] = '"';
            while ((ch = fgetc(input)) != EOF) {
                if (len + 1 < sizeof(buf)) buf[len++] = (char)ch;
                if (ch == '\\') {
                    int esc = fgetc(input);
                    if (esc == EOF) break;
                    if (len + 1 < sizeof(buf)) buf[len++] = (char)esc;
                } else if (ch == '"') {
                    break;
                }
            }
            buf[len] = '\0';
            emit_token(buf, "STRING_LITERAL");
            continue;
        }

        if (ch == '\'') {
            char buf[64];
            size_t len = 0;
            buf[len++] = '\'';
            while ((ch = fgetc(input)) != EOF) {
                if (len + 1 < sizeof(buf)) buf[len++] = (char)ch;
                if (ch == '\\') {
                    int esc = fgetc(input);
                    if (esc == EOF) break;
                    if (len + 1 < sizeof(buf)) buf[len++] = (char)esc;
                } else if (ch == '\'') {
                    break;
                }
            }
            buf[len] = '\0';
            emit_token(buf, "CHAR_LITERAL");
            continue;
        }

        int next = fgetc(input);
        char two[3] = {(char)ch, (next != EOF) ? (char)next : '\0', '\0'};
        char one[2] = {(char)ch, '\0'};

        if (strcmp(two, "==") == 0 || strcmp(two, "!=") == 0 ||
            strcmp(two, "<=") == 0 || strcmp(two, ">=") == 0) {
            emit_token(two, "REL_OP");
        } else if (strcmp(two, "&&") == 0 || strcmp(two, "||") == 0) {
            emit_token(two, "LOGIC_OP");
        } else if (strcmp(two, "++") == 0 || strcmp(two, "--") == 0) {
            emit_token(two, "INC_DEC_OP");
        } else if (strcmp(two, "+=") == 0 || strcmp(two, "-=") == 0 ||
                   strcmp(two, "*=") == 0 || strcmp(two, "%=") == 0 ||
                   strcmp(two, "&=") == 0 || strcmp(two, "|=") == 0 ||
                   strcmp(two, "^=") == 0) {
            emit_token(two, "ASSIGN_OP");
        } else if (strcmp(two, "<<") == 0 || strcmp(two, ">>") == 0) {
            int third = fgetc(input);
            if (third == '=') {
                char three[4] = {(char)ch, (char)next, '=', '\0'};
                emit_token(three, "ASSIGN_OP");
            } else {
                if (third != EOF) ungetc(third, input);
                emit_token(two, "SHIFT_OP");
            }
        } else if (strcmp(two, "->") == 0) {
            emit_token(two, "ARROW");
        } else {
            if (next != EOF) ungetc(next, input);
            switch (ch) {
                case '+': case '-': case '*': case '%':
                    emit_token(one, "ARITH_OP"); break;
                case '<': case '>':
                    emit_token(one, "REL_OP"); break;
                case '=':
                    emit_token(one, "ASSIGN_OP"); break;
                case '!': case '~':
                    emit_token(one, "UNARY_OP"); break;
                case '&': case '|': case '^':
                    emit_token(one, "BIT_OP"); break;
                case '(': emit_token(one, "LPAREN"); break;
                case ')': emit_token(one, "RPAREN"); break;
                case '{': emit_token(one, "LBRACE"); break;
                case '}': emit_token(one, "RBRACE"); break;
                case '[': emit_token(one, "LBRACKET"); break;
                case ']': emit_token(one, "RBRACKET"); break;
                case ';': emit_token(one, "SEMICOLON"); break;
                case ',': emit_token(one, "COMMA"); break;
                case '.': emit_token(one, "DOT"); break;
                case ':': emit_token(one, "COLON"); break;
                case '?': emit_token(one, "QUESTION"); break;
                default:  emit_token(one, "UNKNOWN"); break;
            }
        }
    }

    fclose(input);
    return 0;
}
