/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: semantic.c
 * Description: Semantic analysis implementation file
 * Author: [Martin Synák] (xsynakm00)
 * Date: 08.11.2026
 */

#include <stdlib.h>

#include "ast.h"
#include "symtable.h"
#include "error.h"

int semantic_analysis(AstNode* node, symtable_t* symtable)
{
    if (node == NULL) return 0;
    int error = 0;

    /*
        AI prompt: Make switch case structure for every ASTKind, no logic inside  
    */
    switch(node->kind){
        case AST_PROGRAM:

            break;
        case AST_BLOCK:
            break;
        case AST_FUNC:
            break;
        case AST_PARAM:
            break;
        case AST_VAR_DEF:
            break;
        case AST_ASSIGN:
            break;
        case AST_IF:
            break;
        case AST_WHILE:
            break;
        case AST_RETURN:
            break;
        case AST_INT_LIT:
            break;
        case AST_DOUBLE_LIT:
            break;
        case AST_STRING_LIT:
            break;
        case AST_UNIT_LIT:
            break;
        case AST_VAR:
            break;
        case AST_UNARY:
            break;
        case AST_BINARY:
            break;
        case AST_CALL:
            break;
        default:
            return ERROR_INTERNAL;
    }
    return error;
}