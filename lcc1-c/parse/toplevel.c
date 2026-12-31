#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "types.h"
#include "../../lcc_shared/libvector.h"
#include "../../lcc_shared/liberror.h"
#include "../lex/types.h"
#include "util.h"
#include "../env/env.h"
#include "ntl.h"

#define PEEK(by) (peek(tokens, &i, (by)))
#define EXPECT(t) (expect(tokens, &i, (t)))

ast* current_tu;

int add_decl(ast* tu, ast_node* node) {
    vec_grow(tu->declarations, 1);
    ((ast_node**) tu->declarations->data)[tu->declarations->next] = node;
    return tu->declarations->next;
}

void modify_decl(ast* tu, ast_node* node, int pos) {
    ((ast_node**) tu->declarations->data)[pos] = node;
}

c_type* parse_type(vector* tokens, int* _i) {
    int i = *_i;

    int pointer_length = 0;

    bool external = false;
    bool _static = false;
    bool constant = false;

    c_type_base base = INT_BASE_TYPE;
    c_type* type = malloc(sizeof(c_type));

    while (!is_type(PEEK(0))) {
        token* t = PEEK(0);

        if (t->type == TOK_STATIC)
            _static = true;
        else if (t->type == TOK_EXTERN)
            external = true;
        else if (t->type == TOK_CONST)
            constant = false;
        i++;
    }

    token* type_tok = PEEK(0);

    if (!strcmp(type_tok->value, "int")); // no action needed
    else if (!strcmp(type_tok->value, "char"))
        base = TYPE_I8;
    else if (!strcmp(type_tok->value, "void"))
        base = TYPE_VOID;

    i++;

    while (PEEK(0)->type == TOK_STAR) {
        pointer_length++;
        i++;
    }

    type->type = base;
    type->pointer_length = pointer_length;
    type->external = external;
    type->constant = constant;
    type->_static = _static;

    *_i = i;

    return type;
}

void parse_init() {
    ast* tu = malloc(sizeof(ast));
    tu->declarations = vec_init(sizeof(ast_node**), 0);
    current_tu = tu;
    scopes_init();
}

ast_node* parse_toplevel(vector* tokens, int* _i) {
    int i = *_i;

    token* t = PEEK(0);
    i++;
    *_i = i;

    if (t->type == TOK_NUMBER) {
        ast_node* num_node = new_node(AST_INTEGER_LITERAL);
        num_node->content.integer_literal.value = t->value;

        return num_node;
    } else if (t->type == TOK_STRING) {
        ast_node* str_node = new_node(AST_STRING_LITERAL);
        str_node->content.string_literal.value = t->value;

        return str_node;
    } else {
        lcc_error(t->filename, t->line, NULL, "initializer is not a compile-time constant", NULL);
    }

    return NULL;
}

void parse(vector* tokens, scope* s, ast_node* parent) {
    for (int i = 0; i < tokens->elements; i++) {
        token* t = PEEK(0);

        if (!strcmp(t->value, "asm") || !strcmp(t->value, "__asm__")) {
            i++;
            EXPECT(TOK_L_PAREN);
            EXPECT(TOK_STRING);
            ast_node* _asm = new_node(AST_ASSEMBLY_DECL);
            _asm->content.assembly.string = PEEK(-1)->value;
            add_decl(current_tu, _asm);
            EXPECT(TOK_R_PAREN);
            EXPECT(TOK_SEMI);
        } else if (is_type(t) || is_qualifier(t)) { // TODO: add qualifiers
            c_type* t = parse_type(tokens, &i);
            char* name = EXPECT(TOK_IDENTIFIER)->value;

            token* ntok = PEEK(-1);
            if (strcmp(variable_search(current_tu, name, s, false, ntok)->content.variable.name, "__ZERO__")) {
                lcc_error(ntok->filename, ntok->line, NULL, "redefinition of '", name, "'", NULL); 
            }

            ast_node* v = new_node(AST_VARIABLE);
            int pos = add_decl(current_tu, v);

            v->content.variable.name = name;
            v->content.variable.type_info = *t;
            v->content.variable.scope = s->scope;
           
            if (PEEK(0)->type == TOK_EQUAL) {
                v->content.variable.kind = KIND_VARIABLE;
                EXPECT(TOK_EQUAL);
                
                if (s->scope != 0) {
                    i--;
                    ast_node* assignment;
                    i = parse_expression(tokens, i, parent, &assignment);
                    add_node(parent, assignment);
                } else {
                    // TODO: don't do this if static
                    v->content.variable.internal = name;
                    ast_node* init = parse_toplevel(tokens, &i);
                    init->content.integer_literal.type_info = *t;
                    add_node(v, init);
                }

                modify_decl(current_tu, v, pos);
                EXPECT(TOK_SEMI);
                i--;
            } else if (PEEK(0)->type == TOK_L_PAREN) {
                v->content.variable.kind = KIND_FUNCTION;

                EXPECT(TOK_L_PAREN);
                EXPECT(TOK_R_PAREN);

                if (PEEK(0)->type == TOK_SEMI) {
                    v->content.variable.type_info.external = true;
                    modify_decl(current_tu, v, pos);
                    continue;
                }

                EXPECT(TOK_L_CURLY);

                int depth = 1;
                vector* list = vec_init(sizeof(token**), 0);
                while (i < tokens->elements) {
                    if (PEEK(0)->type == TOK_L_CURLY) {
                        depth++;
                    } else if (PEEK(0)->type == TOK_R_CURLY) {
                        depth--;

                        if (depth == 0) {
                            break;
                        }    
                    }
                    
                    vec_grow(list, 1);
                    ((token**) list->data)[list->next] = PEEK(0);

                    i++;
                }

                scope* _s = create_scope(s);
                parse_local(list, 0, v, _s);

                EXPECT(TOK_R_CURLY);
            }

            modify_decl(current_tu, v, pos);
        } else {
            lcc_error(t->filename, t->line, NULL, "unexpected token '", t->value, "'", NULL);
        }
    }
}
