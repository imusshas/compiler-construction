
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

char *keywords[] = {
    "int", "return", "while", "if", "else"
};

int isKeyword(char *word) {
    int i;
    for (i = 0; i < 5; i++) {
        if (strcmp(word, keywords[i]) == 0)
            return 1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    FILE *file;
    int ch, next;
    char word[129];
    int i;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s input_file\n", argv[0]);
        return 1;
    }

    file = fopen(argv[1], "r");

    if (file == NULL) {
        fprintf(stderr, "Error opening file\n");
        return 1;
    }

    while ((ch = fgetc(file)) != EOF) {

        if (isspace((unsigned char)ch))
            continue;

        /* Identifier or keyword */
        if (isalpha((unsigned char)ch) || ch == '_') {
            i = 0;
            word[i++] = (char)ch;

            while ((ch = fgetc(file)) != EOF &&
                   (isalnum((unsigned char)ch) || ch == '_')) {
                if (i < 128)
                    word[i++] = (char)ch;
            }

            word[i] = '\0';

            if (ch != EOF)
                ungetc(ch, file);

            if (isKeyword(word))
                printf("%s,KEYWORD\n", word);
            else
                printf("%s,IDENTIFIER\n", word);
        }

        /* Integer */
        else if (isdigit((unsigned char)ch)) {
            i = 0;
            word[i++] = (char)ch;

            while ((ch = fgetc(file)) != EOF &&
                   isdigit((unsigned char)ch)) {
                if (i < 128)
                    word[i++] = (char)ch;
            }

            word[i] = '\0';

            if (ch != EOF)
                ungetc(ch, file);

            printf("%s,INTEGER\n", word);
        }

        /* Operators, comments and delimiters */
        else {
            next = fgetc(file);

            /* Comments and division */
            if (ch == '/') {
                if (next == '/') {
                    while ((ch = fgetc(file)) != EOF && ch != '\n')
                        ;
                    continue;
                }

                if (next == '*') {
                    int previous = 0;
                    int closed = 0;

                    while ((ch = fgetc(file)) != EOF) {
                        if (previous == '*' && ch == '/') {
                            closed = 1;
                            break;
                        }
                        previous = ch;
                    }

                    if (!closed) {
                        fprintf(stderr, "Unclosed block comment\n");
                        fclose(file);
                        return 1;
                    }

                    continue;
                }

                if (next != EOF)
                    ungetc(next, file);

                printf("/,ARITHMETIC_OPERATOR\n");
            }

            /* Assignment and equality */
            else if (ch == '=') {
                if (next == '=')
                    printf("==,RELATIONAL_OPERATOR\n");
                else {
                    if (next != EOF)
                        ungetc(next, file);
                    printf("=,ASSIGNMENT_OPERATOR\n");
                }
            }

            /* Relational operators */
            else if (ch == '<' || ch == '>') {
                if (next == '=') {
                    printf("%c=,RELATIONAL_OPERATOR\n", ch);
                } else {
                    if (next != EOF)
                        ungetc(next, file);
                    printf("%c,RELATIONAL_OPERATOR\n", ch);
                }
            }

            else if (ch == '!') {
                if (next == '=')
                    printf("!=,RELATIONAL_OPERATOR\n");
                else {
                    if (next != EOF)
                        ungetc(next, file);
                    printf("!,LOGICAL_OPERATOR\n");
                }
            }

            /* Logical operators */
            else if (ch == '&' || ch == '|') {
                if (next == ch) {
                    printf("%c%c,LOGICAL_OPERATOR\n", ch, ch);
                } else {
                    if (next != EOF)
                        ungetc(next, file);
                    printf("%c,UNKNOWN\n", ch);
                }
            }

            /* Arithmetic operators */
            else if (ch == '+' || ch == '-' ||
                     ch == '*' || ch == '%') {
                if (next != EOF)
                    ungetc(next, file);
                printf("%c,ARITHMETIC_OPERATOR\n", ch);
            }

            /* Delimiters */
            else if (ch == '(' || ch == ')' ||
                     ch == '{' || ch == '}' ||
                     ch == '[' || ch == ']' ||
                     ch == ';' || ch == ',') {
                if (next != EOF)
                    ungetc(next, file);
                printf("%c,DELIMITER\n", ch);
            }

            /* Unknown character */
            else {
                if (next != EOF)
                    ungetc(next, file);
                printf("%c,UNKNOWN\n", ch);
            }
        }
    }

    fclose(file);
    return 0;
}
