/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: builtins.h
 * Description: Header file for builtin functions
 * Author: [Michal Verčík] (xvercim00)
 * Date: 10.11.2026
 */

#ifndef BUILTINS_H
#define BUILTINS_H

#include "ast.h"
#include <stdbool.h>
/**
 * Generates IFJcode26 definitions for all built-in functions.
 */
void generate_builtin_function_definitions(void);

/**
 * Generates a built-in function call if the AST call node matches a built-in function.
 * @param expr AST call node
 * @return True if handled as a built-in call, false otherwise
 */
bool generate_builtin_call(AstNode* expr);
#endif
