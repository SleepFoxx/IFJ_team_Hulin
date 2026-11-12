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

void generate_code(AstNode* root);
void generate_expression(AstNode* expr);

#endif
