#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_LEXEME 128

static void emit(const char *lexeme, const char *token)
{
    printf("%s,%s\n", lexeme, token);
}

static int is_keyword(const char *word)
{
    const char *keywords[] = {"int", "if", "else", "while", "return"};
    int i;

    for (i = 0; i < 5; i++) {
        if (strcmp(word, keywords[i]) == 0)
            return 1;
    }
    return 0;
}
static void scan_word(FILE *fp, int first)
{
    char lexeme[MAX_LEXEME + 1];
    int length = 0;
    int number = isdigit(first);
    int c = first;

    while (c != EOF && (number ? isdigit(c) : (isalnum(c) || c == '_'))) {
        if (length < MAX_LEXEME)
            lexeme[length++] = (char)c;
        c = fgetc(fp);
    }
    if (c != EOF)
        ungetc(c, fp);     
    lexeme[length] = '\0';

    if (number)
        emit(lexeme, "INTEGER");
    else if (is_keyword(lexeme))
        emit(lexeme, "KEYWORD");
    else
        emit(lexeme, "IDENTIFIER");
}
static int match(FILE *fp, int expected)
{
    int c = fgetc(fp);

    if (c == expected)
        return 1;
    if (c != EOF)
        ungetc(c, fp);
    return 0;
}

static void skip_line_comment(FILE *fp)
{
    int c;

    do {
        c = fgetc(fp);
    } while (c != EOF && c != '\n');
}
static int skip_block_comment(FILE *fp)
{
    int c;
    int previous = 0;

    while ((c = fgetc(fp)) != EOF) {
        if (previous == '*' && c == '/')
            return 1;
        previous = c;
    }
    return 0;
}
static void scan_symbol(FILE *fp, int c)
{
    char single[2] = {(char)c, '\0'};

    switch (c) {
    case '=':
        if (match(fp, '='))
            emit("==", "RELATIONAL_OPERATOR");
        else
            emit("=", "ASSIGNMENT_OPERATOR");
        break;
    case '!':
        if (match(fp, '='))
            emit("!=", "RELATIONAL_OPERATOR");
        else
            emit("!", "LOGICAL_OPERATOR");
        break;
    case '<':
        emit(match(fp, '=') ? "<=" : "<", "RELATIONAL_OPERATOR");
        break;
    case '>':
        emit(match(fp, '=') ? ">=" : ">", "RELATIONAL_OPERATOR");
        break;
    case '&':
        if (match(fp, '&'))
            emit("&&", "LOGICAL_OPERATOR");
        else
            emit("&", "UNKNOWN");
        break;
    case '|':
        if (match(fp, '|'))
            emit("||", "LOGICAL_OPERATOR");
        else
            emit("|", "UNKNOWN");
        break;
    case '+': case '-': case '*': case '/': case '%':
        emit(single, "ARITHMETIC_OPERATOR");
        break;
    case '(': case ')': case '{': case '}':
    case '[': case ']': case ';': case ',':
        emit(single, "DELIMITER");
        break;
    default:
        putchar(c);
        printf(",UNKNOWN\n");
        break;
    }
}

int main(int argc, char *argv[])
{
    FILE *fp;
    int c;
    int status = 0;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s input.c\n", argv[0]);
        return 1;
    }

    fp = fopen(argv[1], "r");
    if (fp == NULL) {
        perror(argv[1]);
        return 1;
    }

    while ((c = fgetc(fp)) != EOF) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
            continue;

        if (isalpha(c) || isdigit(c) || c == '_') {
            scan_word(fp, c);
        } else if (c == '/' && match(fp, '/')) {
            skip_line_comment(fp);
        } else if (c == '/' && match(fp, '*')) {
            if (!skip_block_comment(fp)) {
                fprintf(stderr, "Error: unclosed block comment\n");
                status = 1;
            }
        } else {
            scan_symbol(fp, c);
        }
    }

    if (ferror(fp)) {
        fprintf(stderr, "Error: could not read %s\n", argv[1]);
        status = 1;
    }
    fclose(fp);
    return status;
}
