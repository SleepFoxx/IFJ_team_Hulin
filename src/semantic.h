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

/**
 *  Perform semantic analysis on the abstract syntax tree (AST).
 *
 *  @param node Pointer to the root node of the AST
 *  @param symtable Pointer to the symbol table
 *  @return 0 if semantic analysis succeeds,
 *          corresponding semantic/internal error code on failure
 */
int semantic_analysis(AstNode* node, symtable_t* symtable);

#endif
