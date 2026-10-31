#include <stdio.h>
#include <string.h>

#define MAX_LEXEME 128

int is_letter(int ch) {
    return (ch >= 'A' && ch <= 'Z') ||
           (ch >= 'a' && ch <= 'z') || ch == '_';
}

int is_digit(int ch) {
    return ch >= '0' && ch <= '9';
}

int is_space_char(int ch) {
    return ch == ' ' || ch == '\t' ||
           ch == '\r' || ch == '\n';
}

int is_keyword(const char *s) {
    return strcmp(s, "int") == 0 ||
           strcmp(s, "if") == 0 ||
           strcmp(s, "else") == 0 ||
           strcmp(s, "while") == 0 ||
           strcmp(s, "return") == 0;
}

int is_delimiter(int ch) {
    return ch == '(' || ch == ')' ||
           ch == '{' || ch == '}' ||
           ch == '[' || ch == ']' ||
           ch == ';' || ch == ',';
}

int put_back(int ch, FILE *input) {
    return ch == EOF || ungetc(ch, input) != EOF;
}

int read_error(FILE *input) {
    if (ferror(input)) {
        fprintf(stderr, "Error: failed while reading input file.\n");
        return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    FILE *input;
    int ch;
    char lexeme[MAX_LEXEME + 1];

    if (argc != 2) {
        fprintf(stderr, "usage: lexical_analyzer input.c\n");
        return 2;
    }

    input = fopen(argv[1], "rb");

    if (input == NULL) {
        perror("input");
        return 2;
    }

    while ((ch = fgetc(input)) != EOF) {
        int next;

        if (is_space_char(ch)) {
            continue;
        }

        if (is_letter(ch)) {
            int length = 0;

            do {
                if (length >= MAX_LEXEME) {
                    fprintf(stderr, "Error: identifier exceeds 128 characters.\n");
                    fclose(input);
                    return 1;
                }

                lexeme[length++] = (char)ch;
                ch = fgetc(input);

            } while (is_letter(ch) || is_digit(ch));

            if (ch == EOF && read_error(input)) {
                fclose(input);
                return 1;
            }

            if (!put_back(ch, input)) {
                fprintf(stderr, "Error: failed to restore look-ahead character.\n");
                fclose(input);
                return 1;
            }

            lexeme[length] = '\0';

            if (is_keyword(lexeme)) {
                printf("%s,KEYWORD\n", lexeme);
            } else {
                printf("%s,IDENTIFIER\n", lexeme);
            }

            continue;
        }

        /* Integer */
        if (is_digit(ch)) {
            int length = 0;

            do {
                if (length >= MAX_LEXEME) {
                    fprintf(stderr, "Error: integer exceeds 128 characters.\n");
                    fclose(input);
                    return 1;
                }

                lexeme[length++] = (char)ch;
                ch = fgetc(input);

            } while (is_digit(ch));

            if (ch == EOF && read_error(input)) {
                fclose(input);
                return 1;
            }

            if (!put_back(ch, input)) {
                fprintf(stderr, "Error: failed to restore look-ahead character.\n");
                fclose(input);
                return 1;
            }

            lexeme[length] = '\0';
            printf("%s,INTEGER\n", lexeme);

            continue;
        }

        if (ch == '/') {
            next = fgetc(input);

            if (next == EOF && read_error(input)) {
                fclose(input);
                return 1;
            }

            if (next == '/') {
                while ((ch = fgetc(input)) != EOF && ch != '\n') {
                    /* Skip comment */
                }

                if (ch == EOF && read_error(input)) {
                    fclose(input);
                    return 1;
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

                if (ch == EOF && read_error(input)) {
                    fclose(input);
                    return 1;
                }

                if (!closed) {
                    fprintf(stderr, "Error: unterminated block comment.\n");
                    fclose(input);
                    return 1;
                }

                continue;
            }

            if (!put_back(next, input)) {
                fprintf(stderr, "Error: failed to restore look-ahead character.\n");
                fclose(input);
                return 1;
            }

            printf("/,ARITHMETIC_OPERATOR\n");
            continue;
        }

        if (ch == '=') {
            next = fgetc(input);

            if (next == EOF && read_error(input)) {
                fclose(input);
                return 1;
            }

            if (next == '=') {
                printf("==,RELATIONAL_OPERATOR\n");
            } else {
                if (!put_back(next, input)) {
                    fprintf(stderr, "Error: failed to restore look-ahead character.\n");
                    fclose(input);
                    return 1;
                }

                printf("=,ASSIGNMENT_OPERATOR\n");
            }

            continue;
        }

  
        if (ch == '!') {
            next = fgetc(input);

            if (next == EOF && read_error(input)) {
                fclose(input);
                return 1;
            }

            if (next == '=') {
                printf("!=,RELATIONAL_OPERATOR\n");
            } else {
                if (!put_back(next, input)) {
                    fprintf(stderr, "Error: failed to restore look-ahead character.\n");
                    fclose(input);
                    return 1;
                }

                printf("!,LOGICAL_OPERATOR\n");
            }

            continue;
        }

        if (ch == '<' || ch == '>') {
            int first = ch;
            next = fgetc(input);

            if (next == EOF && read_error(input)) {
                fclose(input);
                return 1;
            }

            if (next == '=') {
                printf("%c=,RELATIONAL_OPERATOR\n", first);
            } else {
                if (!put_back(next, input)) {
                    fprintf(stderr, "Error: failed to restore look-ahead character.\n");
                    fclose(input);
                    return 1;
                }

                printf("%c,RELATIONAL_OPERATOR\n", first);
            }

            continue;
        }

      
        if (ch == '&' || ch == '|') {
            int first = ch;
            next = fgetc(input);

            if (next == EOF && read_error(input)) {
                fclose(input);
                return 1;
            }

            if (next == first) {
                printf("%c%c,LOGICAL_OPERATOR\n", first, first);
            } else {
                if (!put_back(next, input)) {
                    fprintf(stderr, "Error: failed to restore look-ahead character.\n");
                    fclose(input);
                    return 1;
                }

                printf("%c,UNKNOWN\n", first);
            }

            continue;
        }

       
        if (ch == '+' || ch == '-' || ch == '*' || ch == '%') {
            printf("%c,ARITHMETIC_OPERATOR\n", ch);
        }

        
        else if (is_delimiter(ch)) {
            printf("%c,DELIMITER\n", ch);
        }

      
        else {
            printf("%c,UNKNOWN\n", ch);
        }
    }

    if (read_error(input)) {
        fclose(input);
        return 1;
    }

    if (fclose(input) != 0) {
        fprintf(stderr, "Error: failed to close input file.\n");
        return 1;
    }

    return 0;
}