/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: main.c
 * Description: Compiler entry point
 * Author: [Jakub Hulín] (xhulinj00)
 * Date: 15.11.2026
 */

#include <stdio.h>

#include "ast.h"
#include "codegen.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h"
#include "symtable.h"

static const char* error_message(int code)
{
    switch (code) {
    case ERROR_LEXICAL:
        return "lexical error";
    case ERROR_SYNTAX:
        return "syntax error";
    case ERROR_UNDEFINED_SEMANTIC:
        return "undefined semantic error";
    case ERROR_REDEFINITION_SEMANTIC:
        return "redefinition semantic error";
    case ERROR_FUNCTION_SEMANTIC:
        return "wrong number or type of arguments";
    case ERROR_TYPE_SEMANTIC:
        return "type incompatibility";
    case ERROR_WRITE_SEMANTIC:
        return "assignment to immutable variable";
    case ERROR_OTHER_SEMANTIC:
        return "other semantic error";
    case ERROR_INTERNAL:
        return "internal error";
    default:
        return "unknown error";
    }
}

int main(void)
{
    AstNode* ast = NULL;
    symtable_t* symtable = NULL;
    scanner_init(stdin);

    int err = parse_program(&ast);
    if (err != 0) {
        goto cleanup;
    }

    symtable = symtable_init();
    if (symtable == NULL) {
        err = ERROR_INTERNAL;
        goto cleanup;
    }

    err = semantic_analysis(ast, symtable);
    if (err != 0) {
        goto cleanup;
    }

    generate_code(ast);
    if (fflush(stdout) != 0 || ferror(stdout)) {
        err = ERROR_INTERNAL;
    }

cleanup:
    if (err != 0) {
        fprintf(stderr, "ifj26: error %d: %s\n", err, error_message(err));
    }
    symtable_free(symtable);
    free_ast(ast);
    scanner_free();
    return err;
}
