/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: ast.h
 * Description: header file for ast
 * Author: [Ronnie Rybárik] (xrybarr00)
 * Date: 10.10.2026
 * AI: Prompt: "pomoz mi so zakladnym navrhom architektury hlavicky ast podla mojich specifikacii, dokladne mi vysvetli co je vhodne a co nie je, a preco. navrhni vylepsenia a zmeny ktore budu vhodne pre najjednoduchsie a najpraktickejsie pouzitie v projekte, specifikacie : 1. chcem jeden hlavny univerzalny uzol ktory bude podla typu uzlu menit svoj obsah cez union 2. chcem link listy pre prechadzanie uzlami namiesto dynamickych poli 3. chcem aby kazdy uzol mal informaciu o type a link na dalsi uzol 4. chcem aby kazdy uzol mal informaciu o riadku kde sa nachadza v zdrojovom kode 5. chcem aby kazdy uzol mal informaciu o svojom druhu 6. chcem konstruktory pre kazdy druh uzlu a jeden destruktor pre uvolnenie pamate"
 *     Model: Claude Sonnet 5.5 medium effort
 */

#ifndef AST_H
#define AST_H

#include <stdbool.h>
/* NODES */

typedef enum {
    /* program strucutre */
    AST_PROGRAM,
    AST_FUNC,
    AST_PARAM,
    AST_BLOCK,

    /* statements */
    AST_VAR_DEF,
    AST_ASSIGN,
    AST_IF,
    AST_WHILE,
    AST_RETURN,

    /* expressions */
    AST_INT_LIT,
    AST_DOUBLE_LIT,
    AST_STRING_LIT,
    AST_UNIT_LIT,
    AST_VAR,
    AST_UNARY,
    AST_BINARY,
    AST_CALL,

    /* extenstions */
    AST_FOR,
    AST_BOOL_LIT,
    AST_MEMBER

} AstKind;

/* DATA TYPES */

typedef enum {
    AST_TYPE_UNKNOWN = 0,
    AST_TYPE_INT,
    AST_TYPE_DOUBLE,
    AST_TYPE_STRING,
    AST_TYPE_UNIT,
    AST_TYPE_BOOL, /* result of a relational operator */
    AST_TYPE_ANY /* for function parameters with no type specified */

} AstType;

/* OPERATORS */

typedef enum {
    AST_OP_NEG,
    AST_OP_ADD,
    AST_OP_SUB,
    AST_OP_MUL,
    AST_OP_DIV,
    AST_OP_LT,
    AST_OP_LE,
    AST_OP_GT,
    AST_OP_GE,
    AST_OP_EQ,
    AST_OP_NEQ,

    /* extensions */
    AST_OP_AND,
    AST_OP_OR,
    AST_OP_NOT

} AstOp;

/* NODE STRUCTURE */

typedef struct AstNode AstNode;

struct AstNode {
    AstKind kind;
    int line; /* line of the source code */
    AstType type;
    AstNode* next;

    union {
        /* ast_program */
        struct {
            AstNode* first_child;
        } program;

        /* ast_func */
        struct {
            char* name;
            AstNode* first_param;
            AstType return_type;
            bool is_main;
            AstNode* block;
            int param_list_count;
            int* param_list_sizes;
            bool is_extension;
            char* receiver_name; /* NULL unless this is an extension */
            AstType receiver_type; /* AST_TYPE_UNKNOWN unless this is an extension */
        } func;

        /* ast_param */
        struct {
            char* name;
            AstType param_type;

            // Codegen metadata
            int local_id;
        } param;

        /* ast_block */
        struct {
            AstNode* first_statement;
        } block;

        /* ast_var_def */
        struct {
            char* name;
            bool is_mutable; /* true for var, false for val */
            AstType declared_type;
            AstNode* initial_value;

            // Codegen metadata
            int local_id;
        } var_def;

        /* ast_assign */
        struct {
            char* name;
            AstNode* value;

            // Codegen metadata
            int local_id;
        } assign;

        /* ast_if */
        struct {
            AstNode* condition;
            AstNode* then_branch;
            AstNode* else_branch;
        } if_stmt;

        /* ast_while */
        struct {
            AstNode* condition;
            AstNode* body;
        } while_stmt;

        /* ast_return */
        struct {
            AstNode* return_value;
        } return_stmt;

        /* ast_int_lit */
        struct {
            long long value;
        } int_lit;

        /* ast_double_lit */
        struct {
            double value;
        } double_lit;

        /* ast_string_lit */
        struct {
            char* value;
        } string_lit;

        /* ast_var */
        struct {
            char* name;

            // Codegen metadata
            int local_id;
        } var;

        /* ast_unary */
        struct {
            AstOp op;
            AstNode* operand;
        } unary;

        /* ast_binary */
        struct {
            AstOp op; /* any operator except AST_OP_NEG */
            AstNode* left;
            AstNode* right;
        } binary;

        /* ast_call */
        struct {
            char* name;
            AstNode* first_arg;
            int arg_list_count;
            int* arg_list_sizes;
        } call;

        /* ast_bool_lit */
        struct {
            bool value;
        } bool_lit;

        /* ast_for */
        struct {
            char* loop_var_name;
            AstNode* from;
            AstNode* to;
            bool is_inclusive; /* true = to false = until */
            AstNode* step; /* NULL if no step is given */
            AstNode* conditions; /* linked list of conditions can be NULL */
            AstNode* body;
            int local_id;
            int limit_id;
            int step_id;
        } for_stmt;

        /* ast_member */
        struct {
            AstNode* receiver;
            char* member_name;
            AstNode* first_arg;
            bool has_parentheses; /* true if the member is called with parentheses false if its accessed as a property */
            int arg_list_count; /* 0 = without parentheses, x.m(a)(b) = 2 */
            int* arg_list_sizes; /* NULL = all args in one list */
        } member;
    };
};

/* FUNCTIONS */

AstNode* create_new_node(AstKind kind, int line);

/* constructors for program structure */
AstNode* create_program_node(AstNode* first_child, int line);
AstNode* create_func_node(const char* name, AstNode* first_param, AstType return_type, bool is_main, AstNode* block, int line);
AstNode* create_param_node(const char* name, AstType param_type, int line);
AstNode* create_block_node(AstNode* first_statement, int line);

/* constructors for expressions */
AstNode* create_binary_node(AstOp op, AstNode* left, AstNode* right, int line);
AstNode* create_unary_node(AstOp op, AstNode* operand, int line);
AstNode* create_var_node(const char* name, int line);
AstNode* create_int_lit_node(long long value, int line);
AstNode* create_double_lit_node(double value, int line);
AstNode* create_string_lit_node(const char* value, int line);
AstNode* create_unit_lit_node(int line);
AstNode* create_call_node(const char* name, AstNode* first_arg, int line);

/* constructors for statements */
AstNode* create_var_def_node(const char* name, bool is_mutable, AstType declared_type, AstNode* initial_value, int line);
AstNode* create_assign_node(const char* name, AstNode* value, int line);
AstNode* create_if_node(AstNode* condition, AstNode* then_branch, AstNode* else_branch, int line);
AstNode* create_while_node(AstNode* condition, AstNode* body, int line);
AstNode* create_return_node(AstNode* return_value, int line);

/* helper */
void append_node(AstNode* head, AstNode* new_node); /* head must not be NULL */

/* destructor */
void free_ast(AstNode* node);

/* extensions */
AstNode* create_bool_lit_node(bool value, int line);
AstNode* create_for_node(const char* loop_var_name, AstNode* from, AstNode* to, bool is_inclusive, AstNode* step, AstNode* conditions, AstNode* body, int line);
AstNode* create_member_node(AstNode* receiver, const char* member_name, AstNode* first_arg, bool has_parentheses, int line);

/* extensions helpers */
void ast_set_func_param_lists(AstNode* func_node, int param_list_count, const int* param_list_sizes);
void ast_set_func_receiver(AstNode* func_node, const char* receiver_name, AstType receiver_type);
void ast_set_call_arg_lists(AstNode* call_node, int arg_list_count, const int* arg_list_sizes);
void ast_set_member_arg_lists(AstNode* member_node, int arg_list_count, const int* arg_list_sizes);

#endif
