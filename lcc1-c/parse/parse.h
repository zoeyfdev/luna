#pragma once

#include "ast.h"

extern ast* current_tu;

void parse(vector* tokens, scope* s, ast_node* parent);
void parse_init();
