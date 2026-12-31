#pragma once

#include "ast.h"
#include "../../lcc_shared/libvector.h"

extern scope* current_scope;

int parse_local(vector* tokens, int start, ast_node* decl, scope* s);
int parse_expression(vector* tokens, int i, ast_node* decl, ast_node** r);
