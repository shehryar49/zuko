#ifndef ZUKO_PARSER_H
#define ZUKO_PARSER_H
#include <stdio.h>
#include <stdlib.h>

#include "arena.h"
#include "ast.h"
#include "lexer.h"
#include "zuko-src.h"

typedef struct parser
{
    arena arena;
    lexer lexer;  // an instance of lexer
    size_t col_offset;
    const char* filename;  // the file currently being parsed
    char buffer[256];      // for generating error messages and stuff
    zuko_src* src;         // the source that needs to parsed
    const char* prepend_error_message;
    const char* namespace_name;
    const char* curr_sym;
    int32_t flags;
    Node* expect_error;
    char error_message[1024];
    char error_line[1024];
    bool had_error;
} parser;

parser* parser_init(zuko_src* src);
void parser_prettyprint_error(parser*);
void parser_cleanup(parser*);
Node* parser_build_tree(parser* ctx);
static Node* program(parser* ctx);
BlockNode* block(parser* ctx);
Node* stmt(parser* ctx);
int newlines(parser* ctx);
Node* var_stmt(parser* ctx);
Node* assign_stmt(parser* ctx, Node* lhs);
IfNode* if_stmt(parser* ctx);
FuncNode* func_stmt(parser* ctx);
ForNode* for_stmt(parser* ctx);
ForEachNode* foreach_stmt(parser* ctx);
WhileNode* while_stmt(parser* ctx);
ReturnNode* return_stmt(parser* ctx);
ClassNode* class_stmt(parser* ctx);
BlockNode* class_block(parser* ctx);
NamespaceNode* namespace_stmt(parser* ctx);
BlockNode* namespace_block(parser* ctx);
WhileNode* dowhile_stmt(parser* ctx);
Node* import_stmt(parser* ctx);
TryCatchNode* trycatch_stmt(parser* ctx);
ThrowNode* throw_stmt(parser* ctx);

// Generic Node* return type used for expressions
Node* expr(parser* ctx);
Node* A(parser* ctx);
Node* B(parser* ctx);
Node* C(parser* ctx);
Node* D(parser* ctx);
Node* E(parser* ctx);
Node* F(parser* ctx);
Node* G(parser* ctx);
Node* H(parser* ctx);
Node* comma_separated_expr(parser*);
Node* dictionary(parser*);

#endif
