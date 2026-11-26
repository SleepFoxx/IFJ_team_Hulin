/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: scanner.c
 * Description: Lexical analyzer
 * Author: [Jakub Hulín] (xhulinj00)
 * Date: 12.10.2026
 */
#include "scanner.h"

#include <ctype.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "dstring.h"
#include "error.h"

/* Basic states of the automaton */
typedef enum {
    STATE_START,
    STATE_ID,
    STATE_UNDERSCORE,
    STATE_INT,
    STATE_ZERO,
    STATE_INT_UNDERSCORE,
    STATE_INT_DOT,
    STATE_DOUBLE,
    STATE_DOUBLE_UNDERSCORE,
    STATE_EXP_START,
    STATE_EXP_SIGN,
    STATE_EXP,
    STATE_EXP_UNDERSCORE,
    STATE_STRING_OPEN,
    STATE_STRING,
    STATE_STRING_ESCAPE,
    STATE_STRING_EMPTY,
    STATE_ML_STRING,
    STATE_ML_QUOTE1,
    STATE_ML_QUOTE2,
    STATE_AT,
    STATE_ISTR_OPEN,
    STATE_ISTR_EMPTY,
    STATE_ISTR_TEXT,
    STATE_ISTR_ESCAPE,
    STATE_ISTR_DOLLAR,
    STATE_ISTR_ID,
    STATE_ISTR_QUOTE1,
    STATE_ISTR_QUOTE2,
} ScannerState;

typedef struct {
    bool multiline;
    bool in_expr;
    bool end_pending;
} InterpLevel;

static const struct {
    const char* word;
    TokenType type;
} keywords[] = {
    { "def", TOK_KW_DEF },
    { "do", TOK_KW_DO },
    { "Double", TOK_KW_DOUBLE },
    { "Int", TOK_KW_INT },
    { "String", TOK_KW_STRING },
    { "if", TOK_KW_IF },
    { "else", TOK_KW_ELSE },
    { "then", TOK_KW_THEN },
    { "import", TOK_KW_IMPORT },
    { "return", TOK_KW_RETURN },
    { "Unit", TOK_KW_UNIT },
    { "val", TOK_KW_VAL },
    { "var", TOK_KW_VAR },
    { "while", TOK_KW_WHILE },
    { "Boolean", TOK_KW_BOOLEAN },
    { "true", TOK_KW_TRUE },
    { "false", TOK_KW_FALSE },
    { "extension", TOK_KW_EXTENSION },
};

static FILE* input = NULL;
static int line = 1;

static DString buffer;
static bool buffer_ready = false;

static bool line_has_token = false; /* NEWLINE only after non-empty line */
static bool eol_required = false;

static Token pushed_token;
static bool has_pushed_token = false;

static bool at_line_start = true;
static int line_indent = 0;
static bool tab_in_indent = false;
static bool indent_done = false;
static int logical_indent = 0;
static int paren_depth = 0;
static bool pending_div = false;
static bool pending_dot = false;

static int* indent_stack = NULL;
static size_t indent_count = 0;
static size_t indent_capacity = 0;

static InterpLevel* interp_stack = NULL;
static size_t interp_count = 0;
static size_t interp_capacity = 0;

void token_free(Token* t)
{
    free(t->str_value);
    t->str_value = NULL;
}

void scanner_init(FILE* input_file)
{
    input = input_file;
    line = 1;
    eol_required = false;
    line_has_token = false;
    has_pushed_token = false;
    at_line_start = true;
    line_indent = 0;
    tab_in_indent = false;
    indent_done = false;
    logical_indent = 0;
    paren_depth = 0;
    pending_div = false;
    pending_dot = false;
    indent_count = 0;
    interp_count = 0;
}

void scanner_free(void)
{
    if (buffer_ready) {
        dstring_free(&buffer);
        buffer_ready = false;
    }
    if (has_pushed_token) {
        token_free(&pushed_token);
        has_pushed_token = false;
    }
    free(indent_stack);
    indent_stack = NULL;
    indent_count = 0;
    indent_capacity = 0;
    free(interp_stack);
    interp_stack = NULL;
    interp_count = 0;
    interp_capacity = 0;
    input = NULL;
}

/* Takes over a token */
int scanner_unget(Token* t)
{
    if (has_pushed_token) {
        return ERROR_INTERNAL; /* Only one token can be pushed back */
    }

    pushed_token = *t;
    has_pushed_token = true;
    return 0;
}

/* Reads next char and counts */
static int next_char(void)
{
    int c = getc(input);
    if (c == '\n') {
        line++;
    }
    return c;
}

/* Returns a char back, next_char() reads it again */
static void unget_char(int c)
{
    if (c == EOF) {
        return;
    }
    if (c == '\n') {
        line--;
    }
    ungetc(c, input);
}

/* Returns the current indentation level */
static int indent_top(void)
{
    return indent_count > 0 ? indent_stack[indent_count - 1] : 0;
}

/* Pushes a new indentation level onto the stack */
static int indent_push(int level)
{
    if (indent_count == indent_capacity) {
        size_t capacity = indent_capacity > 0 ? 2 * indent_capacity : 16;
        int* p = realloc(indent_stack, capacity * sizeof(int));
        if (p == NULL) {
            return ERROR_INTERNAL;
        }
        indent_stack = p;
        indent_capacity = capacity;
    }
    indent_stack[indent_count++] = level;
    return 0;
}

/* Opens new interpol string level */
static int interp_push(bool multiline, bool end_pending)
{
    if (interp_count == interp_capacity) {
        size_t capacity = interp_capacity > 0 ? 2 * interp_capacity : 8;
        InterpLevel* p = realloc(interp_stack, capacity * sizeof(InterpLevel));
        if (p == NULL) {
            return ERROR_INTERNAL;
        }
        interp_stack = p;
        interp_capacity = capacity;
    }
    interp_stack[interp_count++] = (InterpLevel) { .multiline = multiline, .in_expr = false, .end_pending = end_pending };
    return 0;
}

/* Finished a token without a value */
static int make_token(Token* out, TokenType type)
{
    out->type = type;
    if (type != TOK_NEWLINE && type != TOK_EOF && type != TOK_INDENT && type != TOK_DEDENT) {
        line_has_token = true;
    }
    return 0;
}

/* Make a token from value in the buffer */
static int make_string_token(Token* out, TokenType type)
{
    out->str_value = dstring_copy(&buffer);
    if (out->str_value == NULL) {
        return ERROR_INTERNAL;
    }
    return make_token(out, type);
}

/* Make a token for identifier or keyword */
static int make_id_token(Token* out)
{
    const char* word = dstring_cstr(&buffer);
    for (size_t i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++) {
        if (strcmp(word, keywords[i].word) == 0) {
            return make_token(out, keywords[i].type);
        }
    }
    return make_string_token(out, TOK_ID);
}

/* True if c is a letter, digit or '_' which must not directly follow a number (12ab) */
static bool number_followed_by_letter(int c)
{
    return isalnum(c) || c == '_';
}
/* Make a token for an integer */
static int make_int_token(Token* out)
{
    out->int_value = strtoll(dstring_cstr(&buffer), NULL, 10);
    return make_token(out, TOK_INT);
}

/* Make a token for a double */
static int make_double_token(Token* out)
{
    out->double_value = strtod(dstring_cstr(&buffer), NULL);
    if (isinf(out->double_value)) {
        return ERROR_LEXICAL;
    }
    return make_token(out, TOK_DOUBLE);
}

/* Make a token for the @main keyword */
static int make_at_main_token(Token* out)
{
    if (strcmp(dstring_cstr(&buffer), "main") != 0) {
        return ERROR_LEXICAL;
    }
    return make_token(out, TOK_AT_MAIN);
}

/* Indentation of first token on line
 * Returns 0 if token may follow, otherwise value for scanner_next
 * indent/dedent token stored in token_out
 */
static int handle_line_start(Token* token_out, bool* emitted)
{
    *emitted = false;
    if (tab_in_indent) {
        return ERROR_LEXICAL;
    }
    if (paren_depth > 0) {
        if (line_indent <= logical_indent) {
            return ERROR_LEXICAL;
        }
    } else if (line_indent > indent_top()) {
        if (indent_push(line_indent) != 0) {
            return ERROR_INTERNAL;
        }
        *emitted = true;
        return make_token(token_out, TOK_INDENT);
    } else if (line_indent < indent_top()) {
        indent_count--;
        if (line_indent > indent_top()) {
            return ERROR_LEXICAL;
        }
        *emitted = true;
        return make_token(token_out, TOK_DEDENT);
    } else {
        logical_indent = line_indent;
    }
    at_line_start = false;
    return 0;
}

int scanner_next(Token* token_out)
{
    token_out->type = TOK_EOF;
    token_out->line = line;
    token_out->int_value = 0;
    token_out->double_value = 0.0;
    token_out->str_value = NULL;

    if (has_pushed_token) {
        *token_out = pushed_token;
        has_pushed_token = false;
        return 0;
    }

    if (!buffer_ready) {
        if (dstring_init(&buffer) != 0) {
            return ERROR_INTERNAL;
        }
        buffer_ready = true;
    }
    dstring_clear(&buffer);

    if (pending_dot) {
        pending_dot = false;
        return make_token(token_out, TOK_DOT);
    }

    if (pending_div) {
        bool emitted;
        int err = handle_line_start(token_out, &emitted);
        if (err != 0 || emitted) {
            return err;
        }
        pending_div = false;
        return make_token(token_out, TOK_DIV);
    }

    ScannerState state = STATE_START;

    if (interp_count > 0 && !interp_stack[interp_count - 1].in_expr) {
        if (interp_stack[interp_count - 1].end_pending) {
            interp_count--;
            return make_token(token_out, TOK_ISTR_END);
        }
        state = STATE_ISTR_TEXT;
    }

    while (true) {
        int c = next_char();

        switch (state) {
        case STATE_START:
            token_out->line = line;
            if (eol_required && c != ' ' && c != '\t' && c != '\n' && c != EOF && c != '/') {
                return ERROR_LEXICAL;
            }
            if (at_line_start && c != ' ' && c != '\t' && c != '\n' && c != EOF && c != '/') {
                bool emitted;
                int err = handle_line_start(token_out, &emitted);
                if (err != 0 || emitted) {
                    unget_char(c);
                    return err;
                }
            }
            switch (c) {
            case ' ':
                if (at_line_start && !indent_done) {
                    line_indent++;
                }
                break;
            case '\t':
                if (at_line_start && !indent_done) {
                    tab_in_indent = true;
                }
                break;
            case '\n':
                if (interp_count > 0) {
                    if (!interp_stack[interp_count - 1].multiline) {
                        unget_char(c);
                        return ERROR_LEXICAL;
                    }
                    break;
                }
                eol_required = false;
                at_line_start = true;
                line_indent = 0;
                tab_in_indent = false;
                indent_done = false;
                if (paren_depth > 0) {
                    break;
                }
                if (line_has_token) {
                    line_has_token = false;
                    token_out->line = line - 1;
                    return make_token(token_out, TOK_NEWLINE);
                }
                break;
            case EOF:
                if (interp_count > 0) {
                    return ERROR_LEXICAL;
                }
                if (line_has_token) {
                    line_has_token = false;
                    return make_token(token_out, TOK_NEWLINE);
                }
                if (indent_count > 0) {
                    indent_count--;
                    return make_token(token_out, TOK_DEDENT);
                }
                return make_token(token_out, TOK_EOF);
            case '(':
                paren_depth++;
                return make_token(token_out, TOK_LPAR);
            case ')':
                if (paren_depth > 0) {
                    paren_depth--;
                }
                return make_token(token_out, TOK_RPAR);
            case '}':
                if (interp_count > 0 && interp_stack[interp_count - 1].in_expr) {
                    interp_stack[interp_count - 1].in_expr = false;
                    return make_token(token_out, TOK_ISTR_EXPR_END);
                }
                return ERROR_LEXICAL;
            case '+':
                return make_token(token_out, TOK_PLUS);
            case '!':
                c = next_char();
                if (c == '=') {
                    return make_token(token_out, TOK_NEQ);
                } else {
                    unget_char(c);
                    return make_token(token_out, TOK_NOT);
                }
            case '&':
                c = next_char();
                if (c == '&') {
                    return make_token(token_out, TOK_AND);
                } else {
                    unget_char(c);
                    return ERROR_LEXICAL;
                }
            case '|':
                c = next_char();
                if (c == '|') {
                    return make_token(token_out, TOK_OR);
                } else {
                    unget_char(c);
                    return ERROR_LEXICAL;
                }
            case '-':
                return make_token(token_out, TOK_MINUS);
            case '*':
                return make_token(token_out, TOK_MUL);
            case '>':
                c = next_char();
                if (c == '=') {
                    return make_token(token_out, TOK_GE);
                } else {
                    unget_char(c);
                    return make_token(token_out, TOK_GT);
                }
            case '<':
                c = next_char();
                if (c == '=') {
                    return make_token(token_out, TOK_LE);
                } else {
                    unget_char(c);
                    return make_token(token_out, TOK_LT);
                }
            case '=':
                c = next_char();
                if (c == '=') {
                    return make_token(token_out, TOK_EQ);
                } else {
                    unget_char(c);
                    return make_token(token_out, TOK_ASSIGN);
                }
            case ':':
                return make_token(token_out, TOK_COLON);
            case ',':
                return make_token(token_out, TOK_COMMA);
            case '.':
                c = next_char();
                if (isdigit(c)) {
                    if (dstring_append_char(&buffer, '.') != 0 || dstring_append_char(&buffer, c) != 0) {
                        return ERROR_INTERNAL;
                    }
                    state = STATE_DOUBLE;
                    break;
                }
                unget_char(c);
                return make_token(token_out, TOK_DOT);
            case ';':
                return make_token(token_out, TOK_SEMICOLON);
            case '/':
                c = next_char();
                if (c == '/') {
                    /* Skip comment */
                    while (true) {
                        c = next_char();
                        if (c == '\n' || c == EOF) {
                            unget_char(c);
                            break;
                        }
                    }
                } else if (c == '*') {
                    /* Skip multi-line comment */
                    int prev = 0;
                    int depth = 1;
                    bool has_newline = false;
                    /* AI:
                     * Prompt: "Skontroluj ci je spravne implementovana kontrola nested komentarov. V pripade chyb poznamenaj kde je logika nespravna"
                     * Model: Claude opus 5.5 effort medium
                     */
                    while (true) {
                        c = next_char();
                        if (c == EOF) {
                            return ERROR_LEXICAL; /* Unterminated comment */
                        }
                        if (c == '\n') {
                            has_newline = true;
                        }
                        if (prev == '*' && c == '/') {
                            depth--;
                            if (depth == 0) {
                                break; /* End of comment */
                            }
                            prev = 0;
                            continue;
                        }
                        if (c == '/') {
                            int cc = next_char();
                            if (cc == '*') {
                                depth++;
                                prev = 0;
                                continue;
                            }
                            unget_char(cc);
                        }
                        prev = c;
                    }
                    if (has_newline) {
                        eol_required = true;
                    } else if (at_line_start) {
                        indent_done = true;
                    }
                } else {
                    unget_char(c);
                    if (eol_required) {
                        return ERROR_LEXICAL;
                    }
                    if (at_line_start) {
                        bool emitted;
                        int err = handle_line_start(token_out, &emitted);
                        if (err != 0) {
                            return err;
                        }
                        if (emitted) {
                            pending_div = true;
                            return 0;
                        }
                    }
                    return make_token(token_out, TOK_DIV);
                }
                break;

            case '"':
                state = STATE_STRING_OPEN;
                break;

            case '@':
                state = STATE_AT;
                break;

            default:
                if (isalpha(c) || c == '_') {
                    if (dstring_append_char(&buffer, c) != 0) {
                        return ERROR_INTERNAL;
                    }
                    state = (c == '_') ? STATE_UNDERSCORE : STATE_ID;
                    break;
                }
                if (isdigit(c)) {
                    if (dstring_append_char(&buffer, c) != 0) {
                        return ERROR_INTERNAL;
                    }
                    state = (c == '0') ? STATE_ZERO : STATE_INT;
                    break;
                }
                return ERROR_LEXICAL;
            }
            break;
        case STATE_ID:
            if (isalnum(c) || c == '_') {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                break;
            }
            if (c == '"' && strcmp(dstring_cstr(&buffer), "s") == 0) {
                dstring_clear(&buffer);
                state = STATE_ISTR_OPEN;
                break;
            }
            unget_char(c);
            return make_id_token(token_out);
        case STATE_UNDERSCORE:
            if (isalnum(c) || c == '_') {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                state = STATE_ID;
                break;
            }
            unget_char(c);
            return ERROR_LEXICAL;
        case STATE_ZERO:
            if (isdigit(c) || c == '_') {
                return ERROR_LEXICAL;
            }
            if (c == '.' || c == 'e' || c == 'E') {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                state = (c == '.') ? STATE_INT_DOT : STATE_EXP_START;
                break;
            }
            if (number_followed_by_letter(c)) {
                return ERROR_LEXICAL;
            }
            unget_char(c);
            return make_int_token(token_out);
        case STATE_INT:
            if (isdigit(c)) {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                break;
            }
            if (c == '_') {
                state = STATE_INT_UNDERSCORE;
                break;
            }
            if (c == '.' || c == 'e' || c == 'E') {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                state = (c == '.') ? STATE_INT_DOT : STATE_EXP_START;
                break;
            }
            if (number_followed_by_letter(c)) {
                return ERROR_LEXICAL;
            }
            unget_char(c);
            return make_int_token(token_out);
        case STATE_INT_UNDERSCORE:
            if (isdigit(c)) {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                state = STATE_INT;
                break;
            }
            unget_char(c);
            return ERROR_LEXICAL;
        case STATE_EXP_START:
            if (c == '+' || c == '-') {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                state = STATE_EXP_SIGN;
                break;
            }
            if (isdigit(c)) {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                state = STATE_EXP;
                break;
            }
            unget_char(c);
            return ERROR_LEXICAL;
        case STATE_INT_DOT:
            if (isdigit(c)) {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                state = STATE_DOUBLE;
                break;
            }
            unget_char(c);
            if (isalpha(c) || c == '_') {
                pending_dot = true;
                return make_int_token(token_out);
            }
            return ERROR_LEXICAL;
        case STATE_DOUBLE:
            if (isdigit(c)) {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                break;
            }
            if (c == '_') {
                state = STATE_DOUBLE_UNDERSCORE;
                break;
            }
            if (c == 'e' || c == 'E') {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                state = STATE_EXP_START;
                break;
            }
            if (c == 'd' || c == 'D') {
                c = next_char();
            }
            if (number_followed_by_letter(c)) {
                return ERROR_LEXICAL;
            }
            unget_char(c);
            return make_double_token(token_out);
        case STATE_DOUBLE_UNDERSCORE:
            if (isdigit(c)) {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                state = STATE_DOUBLE;
                break;
            }
            unget_char(c);
            return ERROR_LEXICAL;
        case STATE_EXP_SIGN:
            if (isdigit(c)) {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                state = STATE_EXP;
                break;
            }
            unget_char(c);
            return ERROR_LEXICAL;
        case STATE_EXP:
            if (isdigit(c)) {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                break;
            }
            if (c == '_') {
                state = STATE_EXP_UNDERSCORE;
                break;
            }
            if (c == 'd' || c == 'D') {
                c = next_char();
            }
            if (number_followed_by_letter(c)) {
                return ERROR_LEXICAL;
            }
            unget_char(c);
            return make_double_token(token_out);
        case STATE_EXP_UNDERSCORE:
            if (isdigit(c)) {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                state = STATE_EXP;
                break;
            }
            unget_char(c);
            return ERROR_LEXICAL;
        case STATE_STRING_OPEN:
            if (c == '"') {
                state = STATE_STRING_EMPTY;
                break;
            }
            if (c == '\\') {
                state = STATE_STRING_ESCAPE;
                break;
            }
            if (c == '\n' || c == EOF) {
                unget_char(c);
                return ERROR_LEXICAL;
            }
            if (dstring_append_char(&buffer, c) != 0) {
                return ERROR_INTERNAL;
            }
            state = STATE_STRING;
            break;
        case STATE_STRING_ESCAPE:
            if (c == 'n') {
                c = '\n';
            } else if (c == 'r') {
                c = '\r';
            } else if (c == 't') {
                c = '\t';
            } else if (c != '\\' && c != '"') {
                unget_char(c);
                return ERROR_LEXICAL;
            }
            if (dstring_append_char(&buffer, c) != 0) {
                return ERROR_INTERNAL;
            }
            state = STATE_STRING;
            break;
        case STATE_STRING:
            if (c == '"') {
                return make_string_token(token_out, TOK_STRING);
            }
            if (c == '\\') {
                state = STATE_STRING_ESCAPE;
                break;
            }
            if (c == '\n' || c == EOF) {
                unget_char(c);
                return ERROR_LEXICAL;
            }
            if (dstring_append_char(&buffer, c) != 0) {
                return ERROR_INTERNAL;
            }
            break;
        case STATE_STRING_EMPTY:
            if (c == '"') {
                state = STATE_ML_STRING;
                break;
            }
            unget_char(c);
            return make_string_token(token_out, TOK_STRING);
        case STATE_ML_STRING:
            if (c == '"') {
                state = STATE_ML_QUOTE1;
                break;
            }
            if (c == EOF) {
                return ERROR_LEXICAL;
            }
            if (dstring_append_char(&buffer, c) != 0) {
                return ERROR_INTERNAL;
            }
            break;
        case STATE_ML_QUOTE1:
            if (c == '"') {
                state = STATE_ML_QUOTE2;
                break;
            }
            if (c == EOF) {
                return ERROR_LEXICAL;
            }
            if (dstring_append_char(&buffer, '"') != 0 || dstring_append_char(&buffer, c) != 0) {
                return ERROR_INTERNAL;
            }
            state = STATE_ML_STRING;
            break;
        case STATE_ML_QUOTE2:
            if (c == '"') {
                return make_string_token(token_out, TOK_STRING);
            }
            if (c == EOF) {
                return ERROR_LEXICAL;
            }
            if (dstring_append_char(&buffer, '"') != 0 || dstring_append_char(&buffer, '"') != 0 || dstring_append_char(&buffer, c) != 0) {
                return ERROR_INTERNAL;
            }
            state = STATE_ML_STRING;
            break;
        case STATE_AT:
            if (isalnum(c) || c == '_') {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                break;
            }
            unget_char(c);
            return make_at_main_token(token_out);

        case STATE_ISTR_OPEN:
            if (c == '"') {
                state = STATE_ISTR_EMPTY;
                break;
            }
            unget_char(c);
            if (interp_push(false, false) != 0) {
                return ERROR_INTERNAL;
            }
            return make_token(token_out, TOK_ISTR_START);
        case STATE_ISTR_EMPTY:
            if (c == '"') {
                if (interp_push(true, false) != 0) {
                    return ERROR_INTERNAL;
                }
                return make_token(token_out, TOK_ISTR_START);
            }
            unget_char(c);
            if (interp_push(false, true) != 0) {
                return ERROR_INTERNAL;
            }
            return make_token(token_out, TOK_ISTR_START);
        case STATE_ISTR_TEXT: {
            InterpLevel* level = &interp_stack[interp_count - 1];
            if (c == '$') {
                if (dstring_len(&buffer) > 0) {
                    unget_char(c);
                    return make_string_token(token_out, TOK_STRING);
                }
                state = STATE_ISTR_DOLLAR;
                break;
            }
            if (c == '"') {
                if (level->multiline) {
                    state = STATE_ISTR_QUOTE1;
                    break;
                }
                if (dstring_len(&buffer) > 0) {
                    unget_char(c);
                    return make_string_token(token_out, TOK_STRING);
                }
                interp_count--;
                return make_token(token_out, TOK_ISTR_END);
            }
            if (c == EOF) {
                return ERROR_LEXICAL;
            }
            if (!level->multiline) {
                if (c == '\n') {
                    unget_char(c);
                    return ERROR_LEXICAL;
                }
                if (c == '\\') {
                    state = STATE_ISTR_ESCAPE;
                    break;
                }
            }
            if (dstring_append_char(&buffer, c) != 0) {
                return ERROR_INTERNAL;
            }
            break;
        }
        case STATE_ISTR_ESCAPE:
            if (c == 'n') {
                c = '\n';
            } else if (c == 'r') {
                c = '\r';
            } else if (c == 't') {
                c = '\t';
            } else if (c != '\\' && c != '"') {
                unget_char(c);
                return ERROR_LEXICAL;
            }
            if (dstring_append_char(&buffer, c) != 0) {
                return ERROR_INTERNAL;
            }
            state = STATE_ISTR_TEXT;
            break;
        case STATE_ISTR_DOLLAR:
            if (c == '$') {
                if (dstring_append_char(&buffer, '$') != 0) {
                    return ERROR_INTERNAL;
                }
                state = STATE_ISTR_TEXT;
                break;
            }
            if (c == '{') {
                interp_stack[interp_count - 1].in_expr = true;
                return make_token(token_out, TOK_ISTR_EXPR_START);
            }
            if (isalpha(c) || c == '_') {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                state = STATE_ISTR_ID;
                break;
            }
            unget_char(c);
            return ERROR_LEXICAL;
        case STATE_ISTR_ID:
            if (isalnum(c) || c == '_') {
                if (dstring_append_char(&buffer, c) != 0) {
                    return ERROR_INTERNAL;
                }
                break;
            }
            unget_char(c);
            if (strcmp(dstring_cstr(&buffer), "_") == 0) {
                return ERROR_LEXICAL;
            }
            {
                int err = make_id_token(token_out);
                if (err == 0 && token_out->type != TOK_ID) {
                    return ERROR_LEXICAL;
                }

                return err;
            }
        case STATE_ISTR_QUOTE1:
            if (c == '"') {
                state = STATE_ISTR_QUOTE2;
                break;
            }
            unget_char(c);
            if (dstring_append_char(&buffer, '"') != 0) {
                return ERROR_INTERNAL;
            }
            state = STATE_ISTR_TEXT;
            break;
        case STATE_ISTR_QUOTE2:
            if (c == '"') {
                if (dstring_len(&buffer) > 0) {
                    interp_stack[interp_count - 1].end_pending = true;
                    return make_string_token(token_out, TOK_STRING);
                }
                interp_count--;
                return make_token(token_out, TOK_ISTR_END);
            }
            unget_char(c);
            if (dstring_append_char(&buffer, '"') != 0 || dstring_append_char(&buffer, '"') != 0) {
                return ERROR_INTERNAL;
            }
            state = STATE_ISTR_TEXT;
            break;
        }
    }
}