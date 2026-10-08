/*
* Projekt: Implementacia kompilatora jazyka IFJ26
* Subor: token.h
* Popis: Hlavna struktura tokenov, rozhranie medzi lexerom a parserom
* Autor: [Jakub Hulin] (xhulinj00)
* AI: Prompt: "Skontroluj ci je definicia tokenu dostatocna a ci je potrebne pridat dalsie polia do struktury. Oznac kategorie prislusnym komentarom."
*     Model: Claude opus 5.5 medium effort
*/
#ifndef TOKEN_H
#define TOKEN_H

typedef enum {
    /* Specialne tokeny */
    TOK_EOF,
    TOK_NEWLINE,
    TOK_INDENT,
    TOK_DEDENT,
    TOK_AT_MAIN,

    /* Literaly */
    TOK_ID,
    TOK_INT,
    TOK_DOUBLE,
    TOK_STRING,

    /* Klucove slova */
    TOK_KW_DEF,
    TOK_KW_DO,
    TOK_KW_DOUBLE,
    TOK_KW_IF,
    TOK_KW_ELSE,
    TOK_KW_IMPORT,
    TOK_KW_RETURN,
    TOK_KW_THEN,
    TOK_KW_UNIT,
    TOK_KW_VAL,
    TOK_KW_WHILE,

    /* Datove typy */
    TOK_KW_INT,
    TOK_KW_STRING,
    TOK_KW_VAR,

    /* Matematicke operatory */
    TOK_PLUS,
    TOK_MINUS,
    TOK_MUL,
    TOK_DIV,
    TOK_LT,
    TOK_LE,
    TOK_GT,
    TOK_GE,
    TOK_EQ,
    TOK_NEQ,
    TOK_ASSIGN,
    TOK_LPAR,
    TOK_RPAR,
    TOK_COLON,
    TOK_COMMA,
    TOK_DOT,
    TOK_SEMICOLON,
} TokenType;

/* Struktura tokenu */
typedef struct {
    TokenType type;
    int line;
    long long int_value;
    double double_value;
    char* str_value;
} Token;

/* Funkcia na uvolnenie str_value tokenu */
void token_free(Token* t);

#endif
