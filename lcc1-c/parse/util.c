#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "ast.h"
#include "types.h"
#include "../lex/types.h"
#include "../../lcc_shared/liberror.h"
#include "../../lcc_shared/libvector.h"
#include "../env/env.h"

vector* scopes;
scope* ROOT_SCOPE;

ast_node* new_node(ast_node_type type) {
    ast_node* n = calloc(1, sizeof(ast_node));
    n->type = type;

    if (type == AST_VARIABLE) {
        n->content.variable.parameters = vec_init(sizeof(variable**), 0);
        n->content.variable.children = vec_init(sizeof(ast_node**), 0);
    }

    return n;
}

bool is_type(token* t) {
    char* v = t->value;
    if (!strcmp(v, "int") || !strcmp(v, "char") || !strcmp(v, "void"))
        return true;
    return false;
}

token* peek(vector* tokens, int* i, int by) {
    if (*i >= tokens->elements) {
        token* t = calloc(1, sizeof(token));
        t->type = TOK_NONE;
        return t;
    }

    return ((token**) tokens->data)[*i + by];
}

token* expect(vector* tokens, int* i, token_type t) {
    token* _t = peek(tokens, i, 0);
    if (_t->type != t)
        lcc_error(_t->filename, _t->line, NULL, "unexpected token '", _t->value, "'", NULL);
    (*i)++;

    return _t;
}

bool is_qualifier(token* t) {
    if (t->type == TOK_SIGNED || t->type == TOK_UNSIGNED || t->type == TOK_SHORT || t->type == TOK_LONG ||
        t->type == TOK_STATIC || t->type == TOK_EXTERN)
        return true;
    return false;
}

void add_node(ast_node* p, ast_node* v) {
    if (p->type == AST_VARIABLE) {
        vec_grow(p->content.variable.children, 1);
        ((ast_node**) p->content.variable.children->data)[p->content.variable.children->next] = v;
    } else {
        lcc_ice(NULL, 0, "invalid variable type to add_node()", NULL);
    }
}

void scopes_init() {
    scopes = vec_init(sizeof(scope**), 1);

    scope* s = malloc(sizeof(scope));
    s->scope = 0;
    s->parent = -1;

    ROOT_SCOPE = s;
    ((scope**) scopes->data)[0] = s;
}

scope* find_scope(int number) {
    for (int i = 0; i < scopes->elements; i++) {
        scope* s = ((scope**) scopes->data)[i];

        if (s->scope == number)
            return s;
    }

    lcc_ice(NULL, 0, "could not find scope", NULL); 
    return NULL;
}

int scope_ticker = 1;
scope* create_scope(scope* parent) {
    scope* s = malloc(sizeof(scope));
    s->scope = scope_ticker++;
    s->parent = parent->scope;

    vec_grow(scopes, 1);
    ((scope**) scopes->data)[scopes->next] = s;

    return s;
}

ast_node* variable_search(ast* tu, char* name, scope* s, bool enforce_nf, token* t) {
SEARCH_TOP:
    for (int i = 0; i < tu->declarations->elements; i++) {
        ast_node* decl = ((ast_node**) tu->declarations->data)[i];
        if (decl->content.variable.scope != s->scope)
            continue;
        if (!strcmp(decl->content.variable.name, name))
            return decl;
    }

    if (s->parent != -1) {
        s = find_scope(s->parent);
        goto SEARCH_TOP;
    } 

    ast_node* empty = calloc(1, sizeof(ast_node));
    empty->content.variable.name = "__ZERO__";

    if (enforce_nf) {
        lcc_error(t->filename, t->line, NULL, "reference to undefined variable '", name, "'", NULL);
    }

    return empty;
}
