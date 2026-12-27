
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

int isKeyword(const char *word)
{
    const char *keywords[] = {
        "int", "if", "else", "while", "return"};

    for (int i = 0; i < 5; i++)
    {
        if (strcmp(word, keywords[i]) == 0)
            return 1;
    }

    return 0;
}

void printToken(const char *lexeme, const char *token)
{
    printf("%s,%s\n", lexeme, token);
}

/* Read an identifier or integer without a fixed-size buffer */
char *readLexeme(FILE *input, int first, int isIdentifier)
{
    size_t capacity = 32;
    size_t length = 0;

    char *lexeme = malloc(capacity);

    if (lexeme == NULL)
        return NULL;

    int c = first;

    while (1)
    {
        int valid;

        if (isIdentifier)
            valid = isalnum((unsigned char)c) || c == '_';
        else
            valid = isdigit((unsigned char)c);

        if (!valid)
            break;

        if (length + 1 >= capacity)
        {
            capacity *= 2;

            char *temp = realloc(lexeme, capacity);

            if (temp == NULL)
            {
                free(lexeme);
                return NULL;
            }

            lexeme = temp;
        }

        lexeme[length++] = (char)c;

        c = fgetc(input);

        if (c == EOF)
            break;
    }

    if (c != EOF)
        ungetc(c, input);

    lexeme[length] = '\0';

    return lexeme;
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "usage: lexical_analyzer input.c\n");
        return 2;
    }

    FILE *input = fopen(argv[1], "rb");

    if (input == NULL)
    {
        perror("input");
        return 2;
    }

    int c, next;

    while ((c = fgetc(input)) != EOF)
    {
        /* Ignore only space, tab, CR and LF */
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
            continue;

        /* Handle comments and division operator */
        if (c == '/')
        {
            next = fgetc(input);

            /* Single-line comment */
            if (next == '/')
            {
                while ((c = fgetc(input)) != EOF &&
                       c != '\n' && c != '\r')
                {
                }

                continue;
            }

            /* Multi-line comment */
            if (next == '*')
            {
                int previous = 0;
                int closed = 0;

                while ((c = fgetc(input)) != EOF)
                {
                    if (previous == '*' && c == '/')
                    {
                        closed = 1;
                        break;
                    }

                    previous = c;
                }

                if (!closed)
                {
                    fprintf(stderr, "Unclosed block comment\n");
                    fclose(input);
                    return 1;
                }

                continue;
            }

            if (next != EOF)
                ungetc(next, input);

            printToken("/", "ARITHMETIC_OPERATOR");
            continue;
        }

        /* Keywords and identifiers */
        if (isalpha((unsigned char)c) || c == '_')
        {
            char *lexeme = readLexeme(input, c, 1);

            if (lexeme == NULL)
            {
                fprintf(stderr, "Memory allocation failed\n");
                fclose(input);
                return 1;
            }

            if (isKeyword(lexeme))
                printToken(lexeme, "KEYWORD");
            else
                printToken(lexeme, "IDENTIFIER");

            free(lexeme);
            continue;
        }

        /* Integer numbers */
        if (isdigit((unsigned char)c))
        {
            char *lexeme = readLexeme(input, c, 0);

            if (lexeme == NULL)
            {
                fprintf(stderr, "Memory allocation failed\n");
                fclose(input);
                return 1;
            }

            printToken(lexeme, "INTEGER");

            free(lexeme);
            continue;
        }

        /* Check two-character operators first */
        next = fgetc(input);

        if (c == '=' && next == '=')
            printToken("==", "RELATIONAL_OPERATOR");

        else if (c == '!' && next == '=')
            printToken("!=", "RELATIONAL_OPERATOR");

        else if (c == '<' && next == '=')
            printToken("<=", "RELATIONAL_OPERATOR");

        else if (c == '>' && next == '=')
            printToken(">=", "RELATIONAL_OPERATOR");

        else if (c == '&' && next == '&')
            printToken("&&", "LOGICAL_OPERATOR");

        else if (c == '|' && next == '|')
            printToken("||", "LOGICAL_OPERATOR");

        else
        {
            if (next != EOF)
                ungetc(next, input);

            char single[2] = {(char)c, '\0'};

            if (c == '=')
                printToken(single, "ASSIGNMENT_OPERATOR");

            else if (c == '<' || c == '>')
                printToken(single, "RELATIONAL_OPERATOR");

            else if (c == '!')
                printToken(single, "LOGICAL_OPERATOR");

            else if (c == '+' || c == '-' ||
                     c == '*' || c == '%')
                printToken(single, "ARITHMETIC_OPERATOR");

            else if (c == '(' || c == ')' ||
                     c == '{' || c == '}' ||
                     c == '[' || c == ']' ||
                     c == ';' || c == ',')
                printToken(single, "DELIMITER");

            else
                printToken(single, "UNKNOWN");
        }
    }

    if (ferror(input))
    {
        perror("input read");
        fclose(input);
        return 1;
    }

    fclose(input);

    return 0;
}
