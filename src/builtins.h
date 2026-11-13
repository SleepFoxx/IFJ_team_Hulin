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
void generate_builtin_function_definitions(void);
bool generate_builtin_call(AstNode* expr);
#endif
