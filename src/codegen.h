/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: codegen.h
 * Description: Codegen header file
 * Author: [Michal Verčík] (xvercim00)
 * Date: 10.11.2026
 */

#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"

/**
 * Generates the complete IFJcode26 program to stdout.
 * @param root AST program root node.
 */
void generate_code(AstNode* root);

/**
 * Generates instructions for an expression and pushes the result onto the stack.
 * @param expr AST expression node.
 */
void generate_expression(AstNode* expr);

/**
 * Generates instructions for a statement without leaving values on the stack.
 * @param stmt AST statement node.
 */
void generate_statement(AstNode* stmt);

#endif
