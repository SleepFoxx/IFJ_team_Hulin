/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: token.h
 * Description: Main token structure, interface between lexer and parser
 * Author: [Jakub Hulin] (xhulinj00)
 * Date: 08.10.2026
 * AI: Prompt: "Skontroluj ci je definicia tokenu dostatocna a ci je potrebne pridat dalsie polia do struktury. Oznac kategorie prislusnym komentarom."
 *     Model: Claude opus 5.5 medium effort
 */
#ifndef TOKEN_H
#define TOKEN_H

typedef enum {
    /* Special tokens */
    TOK_EOF,
    TOK_NEWLINE,
    TOK_INDENT,
    TOK_DEDENT,
    TOK_AT_MAIN,

    /* Literals */
    TOK_ID,
    TOK_INT,
    TOK_DOUBLE,
    TOK_STRING,

    /* Keywords */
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
    TOK_KW_TRUE,
    TOK_KW_FALSE,

    /* Data types */
    TOK_KW_INT,
    TOK_KW_STRING,
    TOK_KW_VAR,
    TOK_KW_BOOLEAN,

    /* Mathematical operators */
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
    TOK_NOT,
    TOK_AND,
    TOK_OR,
    TOK_KW_EXTENSION,
    TOK_ISTR_START,
    TOK_ISTR_END,
    TOK_ISTR_EXPR_START,
    TOK_ISTR_EXPR_END,
} TokenType;

/* Structure of a token */
typedef struct {
    TokenType type;
    int line;
    long long int_value;
    double double_value;
    char* str_value;
} Token;

/* Function to free the str_value of a token */
void token_free(Token* t);

#endif
