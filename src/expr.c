/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: expr.c
 * Description: Precedence expression parser
 * Author: [Jakub Hulín] (xhulinj00)
 * Date: 09.11.2026
 */
#include "expr.h"
#include "error.h"
#include "scanner.h"
#include "stack.h"
#include "token.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/* AI Prompt: "Skontroluj spravnost precedencnej tabulky podla mojho dokumentu Book1.xlsx. Ak najdes nejaku nezrovnalost upozorni ma"
 * Model: Claude Opus 5.5 medium effort
 */
static const char prec_table[PREC_COUNT][PREC_COUNT] = {
    { '<', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '>', '>', '<', '<', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '>', '>', '<', '<', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '<', '<', '<', '<', ' ', ' ', ' ', ' ', '>', '>', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '<', '<', '<', '<', ' ', ' ', ' ', ' ', '>', '>', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '<', '<', '<', '<', ' ', ' ', ' ', ' ', '>', '>', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '<', '<', '<', '<', ' ', ' ', ' ', ' ', '>', '>', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '<', '<', '<', '<', '<', '<', '<', '<', ' ', ' ', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '<', '<', '<', '<', '<', '<', '<', '<', ' ', ' ', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '=', '<', ' ', '<', '<', '<' },
    { ' ', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', ' ', '>', ' ', '>', ' ', '>', '>' },
    { ' ', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', ' ', '>', ' ', '>', ' ', '>', '>' },
    { '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', ' ', '<', ' ', '<', '<', '<' },
    { '<', '>', '>', '>', '>', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '>', '<', '>', '<', '>', '>' },
    { '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '<', '>', '<', '>', '<', '<', '>' },
};

/* Map the current token to a symbol in prec table
 * after = true if operand was read just before
 * IDs, literals, true/false are operands
 * other token ends the expression
 */
static PrecSymbol token_to_prec(const Token* token, bool after)
{
    switch (token->type) {
    case TOK_PLUS:
        return PREC_PLUS;
    case TOK_MINUS:
        return after ? PREC_MINUS : PREC_UMINUS;
    case TOK_MUL:
        return PREC_MUL;
    case TOK_DIV:
        return PREC_DIV;
    case TOK_LT:
        return PREC_LT;
    case TOK_LE:
        return PREC_LE;
    case TOK_GT:
        return PREC_GT;
    case TOK_GE:
        return PREC_GE;
    case TOK_EQ:
        return PREC_EQ;
    case TOK_NEQ:
        return PREC_NEQ;
    case TOK_LPAR:
        return PREC_LPAR;
    case TOK_RPAR:
        return PREC_RPAR;
    case TOK_NOT:
        return PREC_NOT;
    case TOK_AND:
        return PREC_AND;
    case TOK_OR:
        return PREC_OR;
    case TOK_ID:
    case TOK_INT:
    case TOK_DOUBLE:
    case TOK_STRING:
    case TOK_KW_TRUE:
    case TOK_KW_FALSE:
    case TOK_ISTR_START:
        return PREC_ID;
    default:
        return PREC_DOLLAR;
    }
}

/* Convert token to AST node */
static AstNode* term_node(const Token* token)
{
    switch (token->type) {
    case TOK_ID:
        return create_var_node(token->str_value, token->line);
    case TOK_INT:
        return create_int_lit_node(token->int_value, token->line);
    case TOK_DOUBLE:
        return create_double_lit_node(token->double_value, token->line);
    case TOK_KW_TRUE:
        return create_bool_lit_node(true, token->line);
    case TOK_KW_FALSE:
        return create_bool_lit_node(false, token->line);
    default:
        return create_string_lit_node(token->str_value, token->line);
    }
}

/* Move to the next token, return 0, ERROR_LEXICAL or ERROR_INTERNAL */
static int advance(Parser* parser)
{
    token_free(&parser->current_token);
    return scanner_next(&parser->current_token);
}

static int expr_run(Parser* parser, AstNode* left, AstNode** out);

/*
 * Argument list of call, current token is the first one after '('
 * every argument is full expression, ')' ends it
 * On success, *out is the first argument
 */
static int call_args(Parser* parser, AstNode** out)
{
    AstNode* head = NULL;
    AstNode* tail = NULL;
    int err = 0;
    *out = NULL;

    while (parser->current_token.type != TOK_RPAR) {
        AstNode* arg = NULL;
        err = expr_run(parser, NULL, &arg);
        if (err != 0) {
            free_ast(head);
            return err;
        }
        if (head == NULL) {
            head = arg;
        } else {
            tail->next = arg;
        }
        tail = arg;

        if (parser->current_token.type != TOK_COMMA) {
            break;
        }
        int comma_line = parser->current_token.line;
        err = advance(parser);
        if (err != 0) {
            free_ast(head);
            return err;
        }
        if (parser->current_token.type == TOK_RPAR && parser->current_token.line <= comma_line) {
            free_ast(head);
            return ERROR_SYNTAX;
        }
    }
    if (parser->current_token.type != TOK_RPAR) {
        free_ast(head);
        return ERROR_SYNTAX;
    }
    err = advance(parser);
    if (err != 0) {
        free_ast(head);
        return err;
    }
    *out = head;
    return 0;
}

/*
 * Argument lists in a row
 * all args go into one gain
 * no ')' *count = 0, caller frees *sizes
 */
static int arg_lists(Parser* parser, AstNode** first_arg, int* count, int** sizes)
{
    AstNode* head = NULL;
    AstNode* tail = NULL;
    int* list_sizes = NULL;
    int lists = 0;
    *first_arg = NULL;
    *count = 0;
    *sizes = NULL;

    while (parser->current_token.type == TOK_LPAR) {
        int* bigger = realloc(list_sizes, (lists + 1) * sizeof(int));
        if (bigger == NULL) {
            free(list_sizes);
            free_ast(head);
            return ERROR_INTERNAL;
        }
        list_sizes = bigger;

        AstNode* args = NULL;
        int err = advance(parser);
        if (err == 0) {
            err = call_args(parser, &args);
        }
        if (err != 0) {
            free(list_sizes);
            free_ast(head);
            return err;
        }
        if (args != NULL) {
            if (head == NULL) {
                head = args;
            } else {
                tail->next = args;
            }
        }
        int size = 0;
        for (AstNode* arg = args; arg != NULL; arg = arg->next) {
            tail = arg;
            size++;
        }
        list_sizes[lists++] = size;
    }

    *first_arg = head;
    *count = lists;
    *sizes = list_sizes;
    return 0;
}

/* Members after an opperand: .id, .id(args), .id(a)(b) and .a.b
 * *node is reciever, on success replaced bz member node
 * on error *node is freed and set to NULL
 */
static int postfix(Parser* parser, AstNode** node)
{
    while (parser->current_token.type == TOK_DOT) {
        int line = parser->current_token.line;
        int err = advance(parser);
        if (err == 0 && parser->current_token.type != TOK_ID) {
            err = ERROR_SYNTAX;
        }
        if (err != 0) {
            free_ast(*node);
            *node = NULL;
            return err;
        }

        char* name = parser->current_token.str_value;
        parser->current_token.str_value = NULL;

        AstNode* args = NULL;
        int count = 0;
        int* sizes = NULL;
        err = advance(parser);
        if (err == 0) {
            err = arg_lists(parser, &args, &count, &sizes);
        }
        if (err != 0) {
            free(name);
            free_ast(*node);
            *node = NULL;
            return err;
        }

        *node = create_member_node(*node, name, args, count > 0, line);
        ast_set_member_arg_lists(*node, count, sizes);
        free(sizes);
        free(name);
    }
    return 0;
}

/*
 * Operand that starts with id, id itself is consumed
 * '(' after it = call (FUNEXP), otherwise variable
 */
static int id_operand(Parser* parser, const char* name, int line, AstNode** out)
{
    *out = NULL;
    if (parser->current_token.type != TOK_LPAR) {
        *out = create_var_node(name, line);
        return postfix(parser, out);
    }

    AstNode* args = NULL;
    int count = 0;
    int* sizes = NULL;
    int err = arg_lists(parser, &args, &count, &sizes);
    if (err != 0) {
        return err;
    }
    *out = create_call_node(name, args, line);
    ast_set_call_arg_lists(*out, count, sizes);
    free(sizes);
    return postfix(parser, out);
}

/*
 * One part of s"...", cur tok is TOK_STRING, ID or ISTR_EXPR_START
 * text stays string, $id and ${expr} are in toStr(...)
 */
static int interp_part(Parser* parser, AstNode** out)
{
    int line = parser->current_token.line;
    TokenType type = parser->current_token.type;
    AstNode* value = NULL;
    int err = 0;
    *out = NULL;

    if (type == TOK_STRING || type == TOK_ID) {
        value = term_node(&parser->current_token);
        err = advance(parser);
    } else if (type == TOK_ISTR_EXPR_START) {
        err = advance(parser);
        if (err == 0) {
            err = expr_run(parser, NULL, &value);
        }
        if (err == 0 && parser->current_token.type != TOK_ISTR_EXPR_END) {
            err = ERROR_SYNTAX;
        }
        if (err == 0) {
            err = advance(parser);
        }
    } else {
        err = ERROR_SYNTAX;
    }

    if (err != 0) {
        free_ast(value);
        return err;
    }
    *out = (type == TOK_STRING) ? value : create_call_node("toStr", value, line);
    return 0;
}

/* Interpolated string, cur tok is ISTR_START
 * builds part 1 + part 2 + part ...
 */
static int interp_string(Parser* parser, AstNode** out)
{
    int line = parser->current_token.line;
    AstNode* result = NULL;
    *out = NULL;

    int err = advance(parser);
    while (err == 0 && parser->current_token.type != TOK_ISTR_END) {
        int part_line = parser->current_token.line;
        AstNode* part = NULL;
        err = interp_part(parser, &part);
        if (err == 0) {
            result = (result == NULL) ? part : create_binary_node(AST_OP_ADD, result, part, part_line);
        }
    }
    if (err == 0) {
        err = advance(parser);
    }
    if (err != 0) {
        free_ast(result);
        return err;
    }
    *out = (result != NULL) ? result : create_string_lit_node("", line);
    return 0;
}
/* Curr token is an operand, build its node */
static int operand(Parser* parser, AstNode** out)
{
    *out = NULL;
    if (parser->current_token.type == TOK_KW_IF) {
        return parse_if_expr(parser, out);
    }
    if (parser->current_token.type == TOK_ISTR_START) {
        int err = interp_string(parser, out);
        if (err != 0) {
            return err;
        }
        return postfix(parser, out);
    }
    if (parser->current_token.type != TOK_ID) {
        AstNode* node = term_node(&parser->current_token);
        int err = advance(parser);
        if (err != 0) {
            free_ast(node);
            return err;
        }
        *out = node;
        return postfix(parser, out);
    }

    char* name = parser->current_token.str_value;
    int line = parser->current_token.line;
    parser->current_token.str_value = NULL;

    int err = advance(parser);
    if (err == 0) {
        err = id_operand(parser, name, line, out);
    }
    free(name);
    return err;
}

/* Free the AST node of count items */
static void free_handle(StackItem* handle, int count)
{
    for (int i = 0; i < count; i++) {
        free_ast(handle[i].node);
    }
}

/* Binary op -> AST operation */
static AstOp binary_op(PrecSymbol symbol)
{
    switch (symbol) {
    case PREC_PLUS:
        return AST_OP_ADD;
    case PREC_MINUS:
        return AST_OP_SUB;
    case PREC_MUL:
        return AST_OP_MUL;
    case PREC_DIV:
        return AST_OP_DIV;
    case PREC_LT:
        return AST_OP_LT;
    case PREC_LE:
        return AST_OP_LE;
    case PREC_GT:
        return AST_OP_GT;
    case PREC_GE:
        return AST_OP_GE;
    case PREC_EQ:
        return AST_OP_EQ;
    case PREC_AND:
        return AST_OP_AND;
    case PREC_OR:
        return AST_OP_OR;
    default:
        return AST_OP_NEQ;
    }
}

/* True for + - * / < <= > >= == != (in a row in PrecSymbol) */
static bool is_binary(PrecSymbol symbol)
{
    return (symbol >= PREC_PLUS && symbol <= PREC_NEQ) || symbol == PREC_AND || symbol == PREC_OR;
}

/* Reduce the handle on top of stack
 * result is pushed back as ITEM_EXPR
 * return 0, ERROR_SYNTAX or ERROR_INTERNAL
 */
static int reduce(Stack* stack)
{
    StackItem h[3];
    int count = 0;

    while (stack_top(stack) != NULL && stack_top(stack)->kind != ITEM_HANDLE) {
        StackItem item = stack_pop(stack);
        if (count == 3) {
            free_ast(item.node);
            free_handle(h, count);
            return ERROR_SYNTAX;
        }
        h[count++] = item;
    }
    if (stack_top(stack) == NULL) {
        free_handle(h, count);
        return ERROR_SYNTAX;
    }
    stack_pop(stack);

    AstNode* result = NULL;
    int line = 0;

    if (count == 1 && h[0].kind == ITEM_TERM && h[0].sym == PREC_ID) {
        result = h[0].node;
        line = h[0].line;
    } else if (count == 2 && h[1].kind == ITEM_TERM && h[1].sym == PREC_UMINUS && h[0].kind == ITEM_EXPR) {
        result = create_unary_node(AST_OP_NEG, h[0].node, h[1].line);
        line = h[1].line;
    } else if (count == 2 && h[1].kind == ITEM_TERM && h[1].sym == PREC_NOT && h[0].kind == ITEM_EXPR) {
        result = create_unary_node(AST_OP_NOT, h[0].node, h[1].line);
        line = h[1].line;
    } else if (count == 2 && h[1].kind == ITEM_TERM && h[1].sym == PREC_LPAR && h[0].kind == ITEM_TERM && h[0].sym == PREC_RPAR) {
        result = create_unit_lit_node(h[1].line);
        line = h[1].line;
    } else if (count == 3 && h[2].kind == ITEM_TERM && h[2].sym == PREC_LPAR && h[1].kind == ITEM_EXPR && h[0].kind == ITEM_TERM && h[0].sym == PREC_RPAR) {
        result = h[1].node;
        line = h[2].line;
    } else if (count == 3 && h[2].kind == ITEM_EXPR && h[1].kind == ITEM_TERM && is_binary(h[1].sym) && h[0].kind == ITEM_EXPR) {
        result = create_binary_node(binary_op(h[1].sym), h[2].node, h[0].node, h[1].line);
        line = h[1].line;
    } else {
        free_handle(h, count);
        return ERROR_SYNTAX;
    }
    return stack_push(stack, (StackItem) { .kind = ITEM_EXPR, .sym = PREC_DOLLAR, .node = result, .line = line });
}

/* Main loop of precedence analysis
 * left = already parsed first operand
 * stops on a token that cannot continue the expr.
 * handles postfix .member after operand and if expr.
 * on success *out is the AST
 * return 0, ERROR_LEXICAL, ERROR_SYNTAX or ERROR_INTERNAL
 */
static int expr_run(Parser* parser, AstNode* left, AstNode** out)
{
    Stack stack;
    stack_init(&stack);
    *out = NULL;

    int err = stack_push(&stack, (StackItem) { .kind = ITEM_TERM, .sym = PREC_DOLLAR, .node = NULL, .line = 0 });
    if (err == 0 && left != NULL) {
        err = stack_push(&stack, (StackItem) { .kind = ITEM_EXPR, .sym = PREC_DOLLAR, .node = left, .line = left->line });
    }
    if (err != 0) {
        free_ast(left);
        stack_free(&stack);
        return err;
    }

    bool after_operand = (left != NULL);
    int depth = 0;

    while (true) {
        if (after_operand && parser->current_token.type == TOK_DOT) {
            StackItem* top = stack_top(&stack);
            if (top->kind == ITEM_TERM && top->sym == PREC_RPAR) {
                err = reduce(&stack);
                top = stack_top(&stack);
            }
            if (err == 0 && top->kind != ITEM_EXPR) {
                err = ERROR_SYNTAX;
            }
            if (err == 0) {
                err = postfix(parser, &top->node);
            }
            if (err != 0) {
                stack_free(&stack);
                return err;
            }
            continue;
        }
        PrecSymbol a = token_to_prec(&parser->current_token, after_operand);
        PrecSymbol b = stack_top_term(&stack)->sym;

        if (a == PREC_RPAR && depth == 0) {
            a = PREC_DOLLAR;
        }

        if (parser->current_token.type == TOK_KW_IF && !after_operand) {
            StackItem* top = stack_top(&stack);
            if (top->kind == ITEM_TERM && (top->sym == PREC_DOLLAR || top->sym == PREC_LPAR)) {
                a = PREC_ID;
            }
        }

        if (a == PREC_ID && after_operand && depth == 0 && parser->current_token.type == TOK_ID) {
            const char* word = parser->current_token.str_value;
            if (strcmp(word, "to") == 0 || strcmp(word, "until") == 0 || strcmp(word, "by") == 0) {
                a = PREC_DOLLAR;
            }
        }

        if (a == PREC_DOLLAR && b == PREC_DOLLAR) {
            if (stack.top == 2 && stack.items[1].kind == ITEM_EXPR) {
                *out = stack.items[1].node;
                stack.items[1].node = NULL;
                stack_free(&stack);
                return 0;
            }
            stack_free(&stack);
            return ERROR_SYNTAX;
        }

        char rel = prec_table[b][a];
        if (rel == '<' || rel == '=') {
            if (rel == '<') {
                err = stack_insert_handle(&stack);
            }
            AstNode* node = NULL;
            int line = parser->current_token.line;
            if (err == 0) {
                err = (a == PREC_ID) ? operand(parser, &node) : advance(parser);
            }
            if (err == 0) {
                err = stack_push(&stack, (StackItem) { .kind = ITEM_TERM, .sym = a, .node = node, .line = line });
                if (err != 0) {
                    free_ast(node);
                }
            }
            if (err == 0) {
                after_operand = (a == PREC_ID || a == PREC_RPAR);
                if (a == PREC_LPAR) {
                    depth++;
                } else if (a == PREC_RPAR) {
                    depth--;
                }
            }
        } else if (rel == '>') {
            err = reduce(&stack);
        } else {
            err = ERROR_SYNTAX;
        }

        if (err != 0) {
            stack_free(&stack);
            return err;
        }
    }
}

int expr_parse(Parser* parser, AstNode** out)
{
    return expr_run(parser, NULL, out);
}

int expr_parse_id(Parser* parser, const char* name, int line, AstNode** out)
{
    AstNode* left = NULL;
    *out = NULL;
    int err = id_operand(parser, name, line, &left);
    if (err != 0) {
        return err;
    }
    return expr_run(parser, left, out);
}