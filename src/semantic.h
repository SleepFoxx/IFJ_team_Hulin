/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: semantic.h
 * Description: Semantic analysis header file
 * Author: [Martin Synák] (xsynakm00)
 * Date: 08.10.2026
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "symtable.h"

int semantic_analysis(AstNode* node, symtable_t* symtable);

#endif
