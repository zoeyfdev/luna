#pragma once

#include "ast.h"
#include "../lex/types.h"
#include "../../lcc_shared/libvector.h"

ast_node* new_node(ast_node_type type);
bool is_type(token* t);
token* peek(vector* tokens, int* i, int by);
token* expect(vector* tokens, int* i, token_type t);
bool is_qualifier(token* t);
void add_node(ast_node* p, ast_node* v);
void scopes_init();
scope* create_scope(scope* parent);
ast_node* variable_search(ast* tu, char* name, scope* s, bool enforce_nf, token* t);
