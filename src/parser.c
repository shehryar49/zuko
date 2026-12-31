#include "parser.h"

#include <errno.h>
#include <string.h>

#include "ast.h"
#include "lexer.h"
#include "refgraph.h"
#include "str-vec.h"
#include "token.h"
#include "zuko-src.h"

// This parser is not fully fault tolerant
// It just doesn't call exit(1) on any error
// On error, it returns control to the caller
// To make it fully fault tolerant, an 'error' node can be added and returned
// instead of returning NULL on error

#define PARSER_SHIFT(x, y)   \
    Node* x = (Node*)y(ctx); \
    if (!x) return NULL;

#define PARSER_SHIFT_ASSIGN_RETVAL(x, y) \
    x = y(ctx);                          \
    if (!x) return NULL;

#define PARSER_EXPECT(x) \
    if ((expect(x, ctx).type == ERROR_TOKEN) || ctx->had_error) return NULL;

#define PARSER_EXPECT_RET_VOID(x) \
    if ((expect(x, ctx).type == ERROR_TOKEN) || ctx->had_error) return;

#define PARSER_STORE_EXPECT(x, y) \
    token x = expect(y, ctx);     \
    if (x.type == ERROR_TOKEN || ctx->had_error) return NULL;

#define PARSER_GET_TOKEN(x)           \
    x = lexer_get_token(&ctx->lexer); \
    if (x.type == ERROR_TOKEN) PARSE_ERROR(x.content)

#define PARSER_PEEK_TOKEN(x)           \
    x = lexer_peek_token(&ctx->lexer); \
    if (x.type == ERROR_TOKEN) PARSE_ERROR(x.content)

#define PARSER_CONSUME_PEEKED() lexer_move_past_peeked(&ctx->lexer);

#define PARSE_ERROR(x)                \
    {                                 \
        generate_parse_error(ctx, x); \
        return NULL;                  \
    }

#define CREATE_NODE_OOM_ERROR(x) \
    if (!x) PARSE_ERROR("OOM during Node allocation")

parser* parser_init(zuko_src* src)
{
    parser* ctx = malloc(sizeof(parser));
    ctx->filename = src->files.arr[0];
    ctx->src = src;
    ctx->buffer[0] = 0;
    ctx->had_error = false;
    arena_init(&ctx->arena, 4096);
    lexer_set_source(&ctx->lexer, src->sources.arr[0]);
    ctx->lexer.arena = &ctx->arena;
    ctx->namespace_name = NULL;
    ctx->curr_sym = ".root";
    str_vector empty_vec;
    str_vector_init(&empty_vec);
    refgraph_set(&ctx->src->ref_graph, ".root", empty_vec);
    return ctx;
}
void parser_cleanup(parser* ctx)
{
    arena_destroy(&ctx->arena);
    free(ctx);
}
Node* parser_build_tree(parser* ctx)
{
    Node* tree = (Node*)program(ctx);
    return tree;
}

void parser_prettyprint_error(parser* ctx)
{
    if (!ctx->had_error) return;
    fprintf(stderr, "\nFile %s\n", ctx->filename);
    fprintf(stderr, "SyntaxError at line %zu\n", ctx->lexer.line_num);
    fprintf(stderr, "%s\n", ctx->error_line);
    fprintf(stderr, "%s\n", ctx->error_message);
}
static inline void generate_parse_error(parser* ctx, const char* msg)
{
    int idx = str_vector_search(&(ctx->src->files), ctx->filename);
    const char* source_code = ctx->src->sources.arr[idx];
    size_t l = 1;
    size_t k = 0;
    int m = 0;
    while (source_code[k] && l <= ctx->lexer.line_num)
    {
        if (source_code[k] == '\n')
            l += 1;
        else if (l == ctx->lexer.line_num && m < 1023)
            ctx->error_line[m++] = source_code[k];
        k += 1;
    }
    ctx->error_line[m] = 0;
    strncpy(ctx->error_message, msg, sizeof(ctx->error_message));
    ctx->had_error = true;
}

static inline token expect(token_type t, parser* ctx)
{
    token k = lexer_peek_token(&ctx->lexer);

    extern const char* tokentype_to_content[];
    if (t != k.type)
    {
        const char* expected = tokentype_to_content[(int)t];
        const char* got = tokentype_to_content[k.type];
        snprintf(ctx->buffer, 256, "Expected '%s' got '%s'", expected, got);
        generate_parse_error(ctx, ctx->buffer);
        token t;
        t.type = ERROR_TOKEN;
        return t;
    }
    lexer_move_past_peeked(&ctx->lexer);
    return k;
}
int newlines(parser* ctx)
{
    expect(NEWLINE_TOKEN, ctx);
    if (ctx->had_error) return 0;
    int n = 1;
    while (lexer_peek_token(&ctx->lexer).type ==
           NEWLINE_TOKEN)  // safe, PARSER_PEEK_TOKEN wrapper not needed here
    {
        lexer_get_token(&ctx->lexer);
        n++;
    }
    return n;
}
int optional_newlines(parser* ctx)
{
    token t = lexer_peek_token(&ctx->lexer);
    if (t.type == NEWLINE_TOKEN) return newlines(ctx);
    return 0;
}
static Node* program(parser* ctx)
{
    // program -> block
    token t;
    PARSER_SHIFT(n, block);
    PARSER_EXPECT(END_TOKEN);
    return (Node*)n;
}
BlockNode* block(parser* ctx)
{
    // block -> optional_newlines (stmt optional_newlines)*

    token t;
    optional_newlines(ctx);
    BlockNode* program = create_block_node(&ctx->arena);
    CREATE_NODE_OOM_ERROR(program);
    PARSER_PEEK_TOKEN(t);
    while (t.type != R_CURLY_BRACKET_TOKEN && t.type != END_TOKEN)
    {
        PARSER_SHIFT(s, stmt);
        block_add_stmt(program, s);
        optional_newlines(ctx);
        PARSER_PEEK_TOKEN(t);
    }
    return program;
}
Node* stmt(parser* ctx)
{
    lexer* lexer = &ctx->lexer;
    token t;
    PARSER_PEEK_TOKEN(t);
    if (t.type == VAR_TOKEN)
    {
        Node* p = var_stmt(ctx);
        return p;
    }
    else if (t.type == IF_TOKEN)
        return (Node*)if_stmt(ctx);
    else if (t.type == WHILE_TOKEN)
        return (Node*)while_stmt(ctx);
    else if (t.type == DOWHILE_TOKEN)
        return (Node*)dowhile_stmt(ctx);
    else if (t.type == FOR_TOKEN)
        return (Node*)for_stmt(ctx);
    else if (t.type == FOREACH_TOKEN)
        return (Node*)foreach_stmt(ctx);
    else if (t.type == CLASS_TOKEN)
        return (Node*)class_stmt(ctx);
    else if (t.type == NAMESPACE_TOKEN)
        return (Node*)namespace_stmt(ctx);
    else if (t.type == FUNCTION_TOKEN)
        return (Node*)func_stmt(ctx);
    else if (t.type == RETURN_TOKEN)
        return (Node*)return_stmt(ctx);
    else if (t.type == THROW_TOKEN)
    {
        return (Node*)throw_stmt(ctx);
    }
    else if (t.type == BREAK_TOKEN)
    {
        PARSER_CONSUME_PEEKED();
        return (Node*)create_break_node(&ctx->arena, ctx->lexer.line_num);
    }
    else if (t.type == CONTINUE_TOKEN)
    {
        PARSER_CONSUME_PEEKED();
        return create_continue_node(&ctx->arena, ctx->lexer.line_num);
    }
    else if (t.type == IMPORT_TOKEN)
        return (Node*)import_stmt(ctx);
    else if (t.type == TRY_TOKEN)
        return (Node*)trycatch_stmt(ctx);

    //
    ctx->prepend_error_message =
        "Line is neither a valid stmt nor an expression,  ";
    Node* e = expr(ctx);

    if (!e)
    {
        return NULL;
    }
    PARSER_PEEK_TOKEN(t);
    if (t.type == EQ_TOKEN || t.type == ADD_EQ_TOKEN ||
        t.type == SUB_EQ_TOKEN || t.type == DIV_EQ_TOKEN ||
        t.type == MUL_EQ_TOKEN)
        return assign_stmt(ctx, e);
    else if (e->type == call_node)  // some function call
        return e;

    PARSE_ERROR("Unknown statement");
}
Node* var_stmt(parser* ctx)
{
    // var_stmt -> VAR ID EQ expr
    PARSER_EXPECT(VAR_TOKEN);
    PARSER_STORE_EXPECT(id_token, ID_TOKEN);
    char* identifier = id_token.content;
    PARSER_EXPECT(EQ_TOKEN);
    PARSER_SHIFT(e, expr);
    VarNode* stmt =
        create_var_node(&ctx->arena, identifier, e, ctx->lexer.line_num);
    return (Node*)stmt;
}
TryCatchNode* trycatch_stmt(parser* ctx)
{
    // trycatch_stmt -> TRY optional_newlines LCB block RCB CATCH LPAREN ID
    // RPAREN optional_newlines LCB block RCB

    PARSER_EXPECT(TRY_TOKEN);
    optional_newlines(ctx);
    PARSER_EXPECT(L_CURLY_BRACKET_TOKEN);
    PARSER_SHIFT(try_block, block);
    PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);
    PARSER_EXPECT(CATCH_TOKEN);
    PARSER_EXPECT(LParen_TOKEN);
    PARSER_STORE_EXPECT(id_token, ID_TOKEN)
    char* id = id_token.content;
    PARSER_EXPECT(RParen_TOKEN);
    optional_newlines(ctx);
    PARSER_EXPECT(L_CURLY_BRACKET_TOKEN);
    PARSER_SHIFT(catch_block, block);
    PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);

    TryCatchNode* t =
        create_trycatch_node(&ctx->arena, id, (BlockNode*)try_block,
                             (BlockNode*)catch_block, ctx->lexer.line_num);
    CREATE_NODE_OOM_ERROR(t);
    return t;
}

static inline bool add_sym_ref(parser* ctx, const char* name)
{
    /* adds edge from curr_sym to name, indicating curr symbol uses name*/
    if (name == ctx->curr_sym)  // no self loops
        return false;
    printf("adding reference for %s -> %s\n",ctx->curr_sym, name);
    if (!refgraph_getref(&ctx->src->ref_graph, ctx->curr_sym)) return false;
    str_vector* neighbours =
        refgraph_getref(&ctx->src->ref_graph, ctx->curr_sym);
    if (str_vector_search(neighbours, name) == -1)
        str_vector_push(neighbours, strdup(name));
    for(size_t i = 0; i<neighbours->size; i++)
    {
        printf("neighbour: %s\n",neighbours->arr[i]);
    }
    return true;
}
ReturnNode* return_stmt(parser* ctx)
{
    // return_stmt -> RETURN expr
    PARSER_EXPECT(RETURN_TOKEN);
    PARSER_SHIFT(e, expr);
    ReturnNode* r = create_return_node(&ctx->arena, e, ctx->lexer.line_num);
    CREATE_NODE_OOM_ERROR(r);
    return r;
}
ThrowNode* throw_stmt(parser* ctx)
{
    // throw_stmt -> THROW expr
    PARSER_EXPECT(THROW_TOKEN);
    PARSER_SHIFT(e, expr);
    ThrowNode* r = create_throw_node(&ctx->arena, e, ctx->lexer.line_num);
    CREATE_NODE_OOM_ERROR(r);
    return r;
}

static FileNode* import_file_ast(parser* ctx, char* filename)
{
    FILE* fp = fopen(filename, "rb");
    if (!fp)
    {
        generate_parse_error(ctx, strerror(errno));
        return NULL;
    }
    fseek(fp, 0, SEEK_END);
    size_t len = ftell(fp);
    rewind(fp);
    char* text = malloc(sizeof(char) * (len + 1));
    fread(text, 1, len, fp);
    text[len] = 0;
    fclose(fp);

    str_vector files = ctx->src->files;

    if (str_vector_search(&files, filename) != -1)
        return NULL;  // No need to import again

    zuko_src_add_file(ctx->src, filename, text);

    parser parser_ctx_copy = *ctx;
    lexer_set_source(&ctx->lexer, text);
    ctx->filename = filename;
    ctx->lexer.line_num = 1;
    ctx->had_error = false;

    Node* program = parser_build_tree(ctx);

    if (!program || ctx->had_error) return NULL;
    arena a = ctx->arena;
    *ctx = parser_ctx_copy;
    ctx->arena = a;  // keep the new arena values, restoring it to previous
                     // state will cause memory leaks

    FileNode* f = create_file_node(&ctx->arena, filename, (BlockNode*)program);
    CREATE_NODE_OOM_ERROR(f);
    return f;
}

Node* import_stmt(parser* ctx)
{
    // import_stmt -> IMPORT ID | IMPORT "STD" DIV ID | IMPORT STRING
    token tmp;
    PARSER_EXPECT(IMPORT_TOKEN);
    PARSER_PEEK_TOKEN(tmp);
    if (tmp.type == STRING_TOKEN)
    {
        PARSER_CONSUME_PEEKED();
        FileNode* ret = import_file_ast(ctx, tmp.content);
        if (ctx->had_error) return NULL;
        if (ret) return (Node*)ret;
        Node* nop = create_no_op_node(&ctx->arena);
        CREATE_NODE_OOM_ERROR(nop);
        return nop;
    }
    else if (tmp.type == ID_TOKEN)
    {
        PARSER_CONSUME_PEEKED();
        char* libname = tmp.content;
        PARSER_PEEK_TOKEN(tmp);
        if (strcmp(libname, "std") == 0 && tmp.type == DIV_TOKEN)
        {
            PARSER_CONSUME_PEEKED();
            PARSER_STORE_EXPECT(id, ID_TOKEN);

#ifdef _WIN32
            snprintf(ctx->buffer, 256, "C:\\zuko\\std\\%s.zk", id.content);
#else
            snprintf(ctx->buffer, 256, "/opt/zuko/std/%s.zk", id.content);
#endif
            char* filename =
                alloc_str(&ctx->arena, ctx->buffer, strlen(ctx->buffer));
            FileNode* ret = import_file_ast(ctx, filename);
            if (ctx->had_error) return NULL;
            if (ret) return (Node*)ret;
            Node* nop = create_no_op_node(&ctx->arena);
            CREATE_NODE_OOM_ERROR(nop);
            return nop;
        }
        ImportNode* i =
            create_import_node(&ctx->arena, libname, ctx->lexer.line_num);
        CREATE_NODE_OOM_ERROR(i);
        return (Node*)i;
    }
    PARSE_ERROR("Invalid Syntax");
}
ForNode* for_stmt(parser* ctx)
{
    /*
    for_stmt -> FOR LPAREN VAR ID EQ expr TO expr STEP expr RPAREN optional_newlines LCB block RCB |
                FOR LPAREN ID EQ expr TO expr STEP expr RPAREN optional_newlines LCB block RCB |
                FOR LPAREN VAR ID expr TO expr RPAREN optional_newlines LCB block RCB |
                FOR LPAREN ID expr TO expr RPAREN optional_newlines LCB block RCB
    */
    bool declare_lcv = false;
    bool dto_loop = false;
    token tmp;
    PARSER_EXPECT(FOR_TOKEN);
    PARSER_EXPECT(LParen_TOKEN);
    // the loop control variable
    PARSER_PEEK_TOKEN(tmp);
    if ((declare_lcv = (tmp.type == VAR_TOKEN))) PARSER_CONSUME_PEEKED();
    PARSER_STORE_EXPECT(id_token, ID_TOKEN);
    char* lcv_name = id_token.content;
    PARSER_EXPECT(EQ_TOKEN);
    // start
    PARSER_SHIFT(start, expr);
    // to/dto keyword
    PARSER_GET_TOKEN(tmp);
    if (tmp.type == TO_TOKEN || (dto_loop = (tmp.type == DTO_TOKEN)))
        ;
    else
        PARSE_ERROR("Expected to/dto keyword after loop's start value");

    PARSER_SHIFT(end, expr);
    // step
    Node* step = NULL;
    PARSER_PEEK_TOKEN(tmp);
    if (tmp.type == STEP_TOKEN)
    {
        PARSER_CONSUME_PEEKED();
        PARSER_SHIFT(tmp, expr);
        step = tmp;
    }
    else
        step = create_num_node(&ctx->arena, "1");

    PARSER_EXPECT(RParen_TOKEN);
    // the body
    BlockNode* body = NULL;
    int n = optional_newlines(ctx);
    PARSER_PEEK_TOKEN(tmp);
    if (n == 1 && tmp.type != L_CURLY_BRACKET_TOKEN)
    {
        body = create_block_node(&ctx->arena);
        PARSER_SHIFT(s, stmt);
        size_t i = 0;
        add_slist_elem(&body->stmt_list, s);
    }
    else
    {
        PARSER_EXPECT(L_CURLY_BRACKET_TOKEN);
        PARSER_SHIFT_ASSIGN_RETVAL(body, block);
        PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);
    }
    ForNode* f = create_for_node(&ctx->arena, lcv_name, declare_lcv, dto_loop, start, end,
                                 step, (BlockNode*)body, ctx->lexer.line_num);
    CREATE_NODE_OOM_ERROR(f);
    return f;
}
ForEachNode* foreach_stmt(parser* ctx)
{
    // foreach_stmt-> FOREACH LPAREN VAR ID COLON expr RPAREN optional_newlines
    // LCB block RCB

    PARSER_EXPECT(FOREACH_TOKEN);
    PARSER_EXPECT(LParen_TOKEN);
    PARSER_EXPECT(VAR_TOKEN);
    PARSER_STORE_EXPECT(id_token, ID_TOKEN);
    char* id = (id_token.content);
    PARSER_EXPECT(COLON_TOKEN);
    Node* iterable = expr(ctx);
    BlockNode* body = NULL;
    PARSER_EXPECT(RParen_TOKEN);
    int n = optional_newlines(ctx);
    token t;
    PARSER_PEEK_TOKEN(t);

    if (t.type != L_CURLY_BRACKET_TOKEN && n == 1)
    {
        body = create_block_node(&ctx->arena);
        PARSER_SHIFT(s, stmt);
        add_slist_elem(&body->stmt_list, s);
    }
    else
    {
        PARSER_EXPECT(L_CURLY_BRACKET_TOKEN);
        PARSER_SHIFT_ASSIGN_RETVAL(body, block);
        PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);
    }
    ForEachNode* f = create_foreach_node(&ctx->arena, id, iterable, body,
                                         ctx->lexer.line_num);
    CREATE_NODE_OOM_ERROR(f);
    return f;
}
NamespaceNode* namespace_stmt(parser* ctx)
{
    // namespace_stmt -> NAMESPACE ID optional_newlines LCB namespace_block RCB
    PARSER_EXPECT(NAMESPACE_TOKEN);
    PARSER_STORE_EXPECT(id_token, ID_TOKEN);
    char* id = id_token.content;
    ctx->namespace_name = id;
    optional_newlines(ctx);
    PARSER_EXPECT(L_CURLY_BRACKET_TOKEN);
    PARSER_SHIFT(block, namespace_block);
    ctx->namespace_name = NULL;
    PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);

    NamespaceNode* n = create_namespace_node(&ctx->arena, id, (BlockNode*)block,
                                             ctx->lexer.line_num);
    return n;
}
BlockNode* namespace_block(parser* ctx)
{
    // namespace_block -> optional_newlines (namespace_decl optional_newlines)*

    lexer* lexer = &ctx->lexer;
    optional_newlines(ctx);
    BlockNode* block = create_block_node(&ctx->arena);
    token t;
    PARSER_PEEK_TOKEN(t);
    while (t.type != END_TOKEN && t.type != R_CURLY_BRACKET_TOKEN)
    {
        if (t.type == VAR_TOKEN)
        {
            PARSER_SHIFT(s, var_stmt);
            add_slist_elem(&block->stmt_list, s);
        }
        else if (t.type == CLASS_TOKEN)
        {
            PARSER_SHIFT(s, class_stmt);
            add_slist_elem(&block->stmt_list, (Node*)s);
        }
        else if (t.type == FUNCTION_TOKEN)
        {
            PARSER_SHIFT(s, func_stmt);
            add_slist_elem(&block->stmt_list, (Node*)s);
        }
        else
            PARSE_ERROR("Unexpected token inside namespace!");
        optional_newlines(ctx);
        PARSER_PEEK_TOKEN(t);
    }
    return block;
}
static inline char* prepend_nm_name(arena* a, const char* namespace_name,
                                    char* name)
{
    if (!namespace_name) return name;
    size_t l1 = strlen(namespace_name);
    size_t l2 = strlen(name);
    size_t len = l1 + l2 + 2;
    char* tmp = arena_alloc(a, len + 1);
    memcpy(tmp, namespace_name, l1);
    tmp[l1] = ':';
    tmp[l1 + 1] = ':';
    memcpy(tmp + l1 + 2, name, l2);
    tmp[len] = 0;
    return tmp;
}
ClassNode* class_stmt(parser* ctx)
{
    // class_stmt -> CLASS ID optional_newlines LCB class_block RCB

    PARSER_EXPECT(CLASS_TOKEN);
    PARSER_STORE_EXPECT(id_token, ID_TOKEN);
    char* id =
        prepend_nm_name(&ctx->arena, ctx->namespace_name, id_token.content);
    token t;
    PARSER_PEEK_TOKEN(t);
    if (t.type == NEWLINE_TOKEN) newlines(ctx);
    PARSER_EXPECT(L_CURLY_BRACKET_TOKEN);
    PARSER_SHIFT(body, class_block);
    PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);
    ClassNode* c = create_class_node(&ctx->arena, id, (BlockNode*)block,
                                     ctx->lexer.line_num);
    return c;
}
BlockNode* class_block(parser* ctx)
{
    // class_block -> optional_newlines (class_decl optional_newlines)*

    lexer* lexer = &ctx->lexer;
    optional_newlines(ctx);
    BlockNode* block = create_block_node(&ctx->arena);
    token t;
    PARSER_PEEK_TOKEN(t);
    while (t.type != END_TOKEN && t.type != R_CURLY_BRACKET_TOKEN)
    {
        Node* s = NULL;
        FuncNode* f = NULL;
        if (t.type == VAR_TOKEN)
        {
            PARSER_SHIFT_ASSIGN_RETVAL(s, var_stmt);
        }
        else if (t.type == FUNCTION_TOKEN)
        {
            PARSER_SHIFT_ASSIGN_RETVAL(f, func_stmt);
        }
        else
            PARSE_ERROR(
                "Only function or variable declarations expected inside "
                "class.");
        block_add_stmt(block, s ? s : (Node*)f);
        optional_newlines(ctx);
        PARSER_PEEK_TOKEN(t);
    }
    return block;
}
WhileNode* while_stmt(parser* ctx)
{
    // while_stmt -> WHILE LPAREN expr RPAREN optional_newlines LCB block RCB
    //         |WHILE LPAREN expr RPAREN newline stmt
    PARSER_EXPECT(WHILE_TOKEN);
    PARSER_EXPECT(LParen_TOKEN);
    PARSER_SHIFT(condition, expr);
    PARSER_EXPECT(RParen_TOKEN);
    token t;
    PARSER_PEEK_TOKEN(t);
    if (t.type == NEWLINE_TOKEN) newlines(ctx);
    PARSER_EXPECT(L_CURLY_BRACKET_TOKEN);
    PARSER_SHIFT(body, block);
    PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);
    WhileNode* stmt = create_while_node(&ctx->arena, condition,
                                        (BlockNode*)body, ctx->lexer.line_num);
    return stmt;
}
WhileNode* dowhile_stmt(parser* ctx)
{
    // dowhile_stmt -> DOWHILE LPAREN expr RPAREN optional_newlines LCB block
    // RCB
    //                 |DOWHILE LPAREN expr RPAREN newline stmt
    PARSER_EXPECT(DOWHILE_TOKEN);
    PARSER_EXPECT(LParen_TOKEN);
    PARSER_SHIFT(condition, expr);
    PARSER_EXPECT(RParen_TOKEN);
    token t;
    PARSER_PEEK_TOKEN(t);
    if (t.type == NEWLINE_TOKEN) newlines(ctx);
    PARSER_EXPECT(L_CURLY_BRACKET_TOKEN);
    PARSER_SHIFT(body, block);
    PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);
    WhileNode* stmt = create_dowhile_node(
        &ctx->arena, condition, (BlockNode*)body, ctx->lexer.line_num);
    return stmt;
}
IfNode* elif_else_blocks(parser* ctx, IfNode* if_stmt)
{
    // elif_else_blocks -> (ELSE IF LPAREN expr RPAREN optional_newlines LCB
    // block RCB optional_newlines)* (ELSE optional_newlines LCB block RCB)?

    token t;
    t.type = ELSE_TOKEN;
    while (t.type == ELSE_TOKEN)
    {
        PARSER_CONSUME_PEEKED();
        PARSER_PEEK_TOKEN(t);
        if (t.type != IF_TOKEN)  // last else block, handle and break loop
        {
            int n = optional_newlines(ctx);
            BlockNode* body = NULL;
            PARSER_PEEK_TOKEN(t);
            if (n == 1 && t.type != L_CURLY_BRACKET_TOKEN)
            {
                PARSER_SHIFT(s, stmt);
                body = create_block_node(&ctx->arena);
                add_slist_elem(&body->stmt_list, s);
            }
            else
            {
                PARSER_EXPECT(L_CURLY_BRACKET_TOKEN);
                PARSER_SHIFT_ASSIGN_RETVAL(body, block);
                PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);
            }
            if_stmt->elseblock = body;
            break;
        }
        PARSER_CONSUME_PEEKED();  // consume that if
        PARSER_EXPECT(LParen_TOKEN);
        PARSER_SHIFT(elif_condition, expr);
        PARSER_EXPECT(RParen_TOKEN);
        int n = optional_newlines(ctx);
        BlockNode* body = NULL;
        PARSER_PEEK_TOKEN(t);
        if (n == 1 && t.type != L_CURLY_BRACKET_TOKEN)
        {
            PARSER_SHIFT(s, stmt);
            body = create_block_node(&ctx->arena);
            add_slist_elem(&body->stmt_list, s);
        }
        else
        {
            PARSER_EXPECT(L_CURLY_BRACKET_TOKEN);
            PARSER_SHIFT_ASSIGN_RETVAL(body, block);
            PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);
        }
        optional_newlines(ctx);
        PARSER_PEEK_TOKEN(t);

        add_slist_elem(&if_stmt->elif_conditions, elif_condition);
        add_slist_elem(&if_stmt->elif_blocks, (Node*)body);
    }
    return if_stmt;
}
IfNode* if_stmt(parser* ctx)
{
    // if_stmt -> IF LPAREN expr RPAREN optional_newlines LCB block RCB
    // (elif_else_blocks)? |
    //            |IF LPAREN expr RPAREN newline stmt (elif_else_blocks)?
    PARSER_EXPECT(IF_TOKEN);
    PARSER_EXPECT(LParen_TOKEN);
    PARSER_SHIFT(condition, expr);
    PARSER_EXPECT(RParen_TOKEN);
    int n = optional_newlines(ctx);
    BlockNode* body = NULL;
    token tmp;
    PARSER_PEEK_TOKEN(tmp);

    if (n == 1 && tmp.type != L_CURLY_BRACKET_TOKEN)
    {
        PARSER_SHIFT(s, stmt);
        body = create_block_node(&ctx->arena);
        CREATE_NODE_OOM_ERROR(body);
        body->stmt_list = s;
    }
    else
    {
        PARSER_EXPECT(L_CURLY_BRACKET_TOKEN);
        PARSER_SHIFT_ASSIGN_RETVAL(body, block);
        PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);
    }
    optional_newlines(ctx);
    // check for elif blocks
    IfNode* stmt = create_if_node(&ctx->arena);
    stmt->if_condition = condition;
    stmt->if_block = body;
    PARSER_PEEK_TOKEN(tmp);
    if (tmp.type == ELSE_TOKEN) elif_else_blocks(ctx, stmt);
    return stmt;
}
Node* func_decl_args(parser* ctx)
{
    // func_decl_args -> func_decl_arg (COMMA func_decl_arg)*

    FuncArgNode* args = NULL;
    size_t len = 0;
    while (true)
    {
        PARSER_EXPECT(VAR_TOKEN);
        PARSER_STORE_EXPECT(id_token, ID_TOKEN);
        char* argname = id_token.content;
        token t;
        PARSER_PEEK_TOKEN(t);
        Node* default_value = NULL;
        if (t.type == EQ_TOKEN)  // =
        {
            PARSER_CONSUME_PEEKED();
            default_value = expr(ctx);
        }
        // build the arg node here
        FuncArgNode* arg =
            create_func_arg_node(&ctx->arena, argname, default_value);

        add_slist_elem((Node**)&args, (Node*)arg);
        PARSER_PEEK_TOKEN(t);
        if (t.type == COMMA_TOKEN)
        {
            PARSER_CONSUME_PEEKED();
        }
        else
            break;
    }
    return (Node*)args;
}
FuncNode* func_stmt(parser* ctx)
{
    // func_stmt -> FUNCTION ID LPAREN func_decl_args? RPAREN optional_newlines
    // LCB block RCB
    token t;
    PARSER_EXPECT(FUNCTION_TOKEN);
    PARSER_STORE_EXPECT(id_token, ID_TOKEN);
    size_t ln = ctx->lexer.line_num;
    char* fn_name =
        prepend_nm_name(&ctx->arena, ctx->namespace_name, id_token.content);
    Node* args = NULL;
    PARSER_EXPECT(LParen_TOKEN);
    PARSER_PEEK_TOKEN(t);
    if (t.type == RParen_TOKEN)
        ;
    else
    {
        PARSER_SHIFT_ASSIGN_RETVAL(args, func_decl_args);
    }
    PARSER_EXPECT(RParen_TOKEN);
    int n = optional_newlines(ctx);
    PARSER_EXPECT(L_CURLY_BRACKET_TOKEN);
    PARSER_SHIFT(body, block);
    PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);

    FuncNode* stmt = create_func_node(&ctx->arena, fn_name, (FuncArgNode*)args,
                                      (BlockNode*)body, ln);
    return stmt;
}
Node* assign_stmt(parser* restrict ctx, Node* lhs)
{
    // assign_stmt -> lval EQ expr
    //              | lval ADD_EQ expr
    //              | lval SUB_EQ expr
    //              | lval MUL_EQ expr
    //              | lval DIV_EQ expr

    token t;
    PARSER_GET_TOKEN(t);
    if (t.type == EQ_TOKEN)
    {
        PARSER_SHIFT(rhs, expr);
        Node* ret = (Node*)create_assign_node(&ctx->arena, lhs, rhs,
                                              ctx->lexer.line_num);
        CREATE_NODE_OOM_ERROR(ret);
        return ret;
    }
    else if (t.type == ADD_EQ_TOKEN)
    {
        PARSER_SHIFT(rhs, expr);
        Node* ret = (Node*)create_assign_add_node(&ctx->arena, lhs, rhs,
                                                  ctx->lexer.line_num);
        CREATE_NODE_OOM_ERROR(ret);
        return ret;
    }
    else if (t.type == SUB_EQ_TOKEN)
    {
        PARSER_SHIFT(rhs, expr);
        Node* ret = (Node*)create_assign_sub_node(&ctx->arena, lhs, rhs,
                                                  ctx->lexer.line_num);
        CREATE_NODE_OOM_ERROR(ret);
        return ret;
    }
    else if (t.type == MUL_EQ_TOKEN)
    {
        PARSER_SHIFT(rhs, expr);
        Node* ret = (Node*)create_assign_mul_node(&ctx->arena, lhs, rhs,
                                                  ctx->lexer.line_num);
        CREATE_NODE_OOM_ERROR(ret);
        return ret;
    }
    else if (t.type == DIV_EQ_TOKEN)
    {
        PARSER_SHIFT(rhs, expr);
        Node* ret = (Node*)create_assign_div_node(&ctx->arena, lhs, rhs,
                                                  ctx->lexer.line_num);
        CREATE_NODE_OOM_ERROR(ret);
        return ret;
    }
    PARSE_ERROR("For assignment statement, expected '=' after lhs ");
    return NULL;
}
bool is_binop1(token_type type)
{
    return (type == AND_TOKEN || type == OR_TOKEN || type == IS_TOKEN);
}
bool is_binop5(token_type type)
{
    return (type == DIV_TOKEN || type == MOD_TOKEN || type == MUL_TOKEN);
}
bool is_binop4(token_type type)
{
    return (type == ADD_TOKEN || type == SUB_TOKEN);
}
bool is_binop3(token_type type)
{
    return (type == BITWISE_XOR_TOKEN || type == BITWISE_AND_TOKEN ||
            type == LSHIFT_TOKEN || type == RSHIFT_TOKEN);
}
bool is_binop2(token_type type)
{
    return (type == LT_TOKEN || type == LTE_TOKEN || type == GT_TOKEN ||
            type == GTE_TOKEN || type == EQUAL_OP_TOKEN ||
            type == NOT_EQUAL_OP_TOKEN);
}
NodeType binop1_to_node_type(token_type type)
{
    if (type == AND_TOKEN)
        return and_node;
    else if (type == OR_TOKEN)
        return or_node;
    else if (type == IS_TOKEN)
        return is_node;
    return end_node;
}
NodeType binop2_to_node_type(token_type type)
{
    if (type == LT_TOKEN)
        return lt_node;
    else if (type == LTE_TOKEN)
        return lte_node;
    else if (type == GT_TOKEN)
        return gt_node;
    else if (type == GTE_TOKEN)
        return gte_node;
    else if (type == EQUAL_OP_TOKEN)
        return equal_node;
    else if (type == NOT_EQUAL_OP_TOKEN)
        return noteq_node;
    return end_node;
}
NodeType binop3_to_node_type(token_type type)
{
    if (type == BITWISE_XOR_TOKEN)
        return xor_node;
    else if (type == BITWISE_AND_TOKEN)
        return bitwiseand_node;
    else if(type == BITWISE_OR_TOKEN)
        return bitwiseor_node;
    else if(type == LSHIFT_TOKEN)
        return lshift_node;
    else if(type == RSHIFT_TOKEN)
        return rshift_node;
    return end_node;
}
NodeType binop4_to_node_type(token_type type)
{
    if (type == ADD_TOKEN)
        return add_node;
    else if (type == SUB_TOKEN)
        return sub_node;
    return end_node;
}
NodeType binop5_to_node_type(token_type type)
{
    if (type == DIV_TOKEN)
        return div_node;
    else if (type == MOD_TOKEN)
        return mod_node;
    else if (type == MUL_TOKEN)
        return mul_node;
    return end_node;
}
Node* expr(parser* ctx)
{
    // expr -> A
    PARSER_SHIFT(n, A);
    return n;
}
Node* A(parser* ctx)
{
    // A -> B (binop1 B)*
    PARSER_SHIFT(lhs, B);
    Node* result = lhs;
    token t;
    PARSER_PEEK_TOKEN(t);
    while (t.type == AND_TOKEN || t.type == OR_TOKEN || t.type == IS_TOKEN)
    {
        PARSER_CONSUME_PEEKED();
        PARSER_SHIFT(rhs, B);
        Node* new_result = (Node*)create_binop_node(
            &ctx->arena, binop1_to_node_type(t.type), result, rhs);
        result = new_result;
        PARSER_PEEK_TOKEN(t);
    }
    return result;
}
Node* B(parser* ctx)
{
    // B -> C (binop1 C)*

    PARSER_SHIFT(lhs, C);
    Node* result = lhs;
    token t;
    PARSER_PEEK_TOKEN(t);

    while (is_binop2(t.type))
    {
        PARSER_CONSUME_PEEKED();
        PARSER_SHIFT(rhs, C);
        Node* new_result = (Node*)create_binop_node(
            &ctx->arena, binop2_to_node_type(t.type), result, rhs);
        result = new_result;
        PARSER_PEEK_TOKEN(t);
    }
    return result;
}
Node* C(parser* ctx)
{
    // C -> D (binop1 D)*

    PARSER_SHIFT(lhs, D);
    Node* result = lhs;
    token t;
    PARSER_PEEK_TOKEN(t);
    while (is_binop3(t.type))
    {
        PARSER_CONSUME_PEEKED();
        PARSER_SHIFT(rhs, D);
        Node* new_result = create_binop_node(
            &ctx->arena, binop3_to_node_type(t.type), result, rhs);
        result = new_result;
        PARSER_PEEK_TOKEN(t);
    }
    return result;
}
Node* D(parser* ctx)
{
    // D -> E (binop1 E)*

    PARSER_SHIFT(lhs, E);
    Node* result = lhs;
    token t;
    PARSER_PEEK_TOKEN(t);
    while (is_binop4(t.type))
    {
        PARSER_CONSUME_PEEKED();
        PARSER_SHIFT(rhs, E);
        Node* new_result = create_binop_node(
            &ctx->arena, binop4_to_node_type(t.type), result, rhs);
        result = new_result;
        PARSER_PEEK_TOKEN(t);
    }
    return result;
}
Node* E(parser* ctx)
{
    // E -> F (binop1 F)*

    PARSER_SHIFT(lhs, F);
    Node* result = lhs;
    token t;
    PARSER_PEEK_TOKEN(t);
    while (is_binop5(t.type))
    {
        PARSER_CONSUME_PEEKED();
        PARSER_SHIFT(rhs, F);
        Node* new_result = create_binop_node(
            &ctx->arena, binop5_to_node_type(t.type), result, rhs);
        result = new_result;
        PARSER_PEEK_TOKEN(t);
    }
    return result;
}
Node* F(parser* ctx)
{
    // F -> SUB G | NOT G | COMPLEMENT G | G

    token t;
    PARSER_PEEK_TOKEN(t);
    if (t.type == NOT_TOKEN)
    {
        PARSER_CONSUME_PEEKED();
        PARSER_SHIFT(to_not, G);
        Node* result = create_unaryop_node(&ctx->arena, not_node, to_not);
        return result;
    }
    else if (t.type == SUB_TOKEN)
    {
        PARSER_CONSUME_PEEKED();
        PARSER_SHIFT(to_neg, G);
        Node* result = create_unaryop_node(&ctx->arena, neg_node, to_neg);
        return result;
    }
    else if (t.type == COMPLEMENT_TOKEN)
    {
        PARSER_CONSUME_PEEKED();
        PARSER_SHIFT(to_complement, G);
        Node* result =
            create_unaryop_node(&ctx->arena, complement_node, to_complement);
        return result;
    }
    return G(ctx);
}
Node* G(parser* ctx)
{
    // G -> H ( DOT id_or_fn_call | BEGIN_LIST expr END_LIST | NAMESPACE_MEMB
    // ID)*

    PARSER_SHIFT(result, H);

    token t;
    PARSER_PEEK_TOKEN(t);
    while ((t.type == BEGIN_LIST_TOKEN | t.type == LParen_TOKEN |
                t.type == DOT_TOKEN ||
            t.type == NAMESPACE_MEMB_TOKEN))
    {
        PARSER_CONSUME_PEEKED();
        if (t.type == DOT_TOKEN)
        {
            PARSER_STORE_EXPECT(id_token, ID_TOKEN);
            char* mname = id_token.content;
            Node* tmp = create_id_node(&ctx->arena, mname);
            Node* memb = create_binop_node(&ctx->arena, memb_node, result, tmp);
            result = memb;
        }
        else if (t.type == NAMESPACE_MEMB_TOKEN)
        {
            PARSER_STORE_EXPECT(id_token, ID_TOKEN);
            if (result->type != id_node)
                PARSE_ERROR(
                    "Error namespace member operator '::' used after "
                    "non-identifier!");
            size_t len1 = strlen(((IdNode*)result)->val);
            size_t len2 = strlen(id_token.content);
            char* concat = arena_alloc(
                &ctx->arena, sizeof(char) * (strlen(((IdNode*)result)->val) +
                                             2 + strlen(id_token.content) + 1));
            memcpy(concat, ((IdNode*)result)->val, len1);
            concat[len1] = ':';
            concat[len1 + 1] = ':';
            memcpy(concat + len1 + 2, id_token.content, len2);
            concat[len1 + len2 + 2] = 0;
            ((IdNode*)result)->val = concat;
        }
        else if (t.type == LParen_TOKEN)
        {
            Node* args = NULL;
            PARSER_PEEK_TOKEN(t);
            if (t.type == RParen_TOKEN)
                ;
            else
            {
                PARSER_SHIFT_ASSIGN_RETVAL(args, comma_separated_expr);
            }
            PARSER_EXPECT(RParen_TOKEN);
            CallNode* fn_call =
                create_call_node(&ctx->arena, result, args, t.ln);
            result = (Node*)fn_call;
        }
        else
        {
            PARSER_SHIFT(idx, expr);
            PARSER_EXPECT(END_LIST_TOKEN);
            Node* index_op =
                create_binop_node(&ctx->arena, index_node, result, idx);
            result = index_op;
        }
        PARSER_PEEK_TOKEN(t);
    }
    return result;
}
Node* H(parser* ctx)
{
    /*
     H -> NUM |
     FLOAT |
     BOOL |
     BYTE |
     STRING |
     ID |
     LPAREN A RPAREN |
     fn_call_stmt |
     BEGIN_LIST comma_separated_expr? END_LIST |
     L_CURLY_BRACKET comma_separated_keyval_pairs? R_CURLY_BRACKET
     */
    
    token t;
    PARSER_GET_TOKEN(t);
    if (t.type == NUM_TOKEN)
        return create_num_node(&ctx->arena, t.content);
    else if (t.type == FLOAT_TOKEN)
        return create_float_node(&ctx->arena, t.content);
    else if (t.type == BYTE_TOKEN)
        return create_byte_node(&ctx->arena, t.content);
    else if (t.type == BOOL_TOKEN)
        return create_bool_node(
            &ctx->arena, (strcmp(t.content, "true") == 0) ? true : false);
    else if (t.type == STRING_TOKEN)
        return create_str_node(&ctx->arena, t.content);
    else if (t.type == NIL_TOKEN)
        return create_nil_node(&ctx->arena);
    else if (t.type == ID_TOKEN)
    {
        add_sym_ref(
            ctx,
            t.content);  // try to add an entry in the refgraph, this id might
        // mark some function/class as used instead of dead
        if (ctx->namespace_name)  // if inside a namespace then a reference to
        // some namespace member 'x' actually means
        // namespace::x
        {
            snprintf(ctx->buffer, 256, "%s::%s", ctx->namespace_name,
                     t.content);
            add_sym_ref(ctx, ctx->buffer);
        }
        return create_id_node(&ctx->arena, t.content);
    }
    else if (t.type == LParen_TOKEN)
    {
        PARSER_SHIFT(n, expr);
        PARSER_EXPECT(RParen_TOKEN);
        return n;
    }
    else if (t.type == BEGIN_LIST_TOKEN)
    {
        PARSER_PEEK_TOKEN(t);
        if (t.type == END_LIST_TOKEN)
        {
            PARSER_CONSUME_PEEKED();
            return create_list_node(&ctx->arena, NULL);  // empty list
        }
        PARSER_SHIFT(values, comma_separated_expr);
        PARSER_EXPECT(END_LIST_TOKEN);
        return create_list_node(&ctx->arena, values);
    }
    else if (t.type == L_CURLY_BRACKET_TOKEN)
    {
        PARSER_PEEK_TOKEN(t);
        if (t.type == R_CURLY_BRACKET_TOKEN)
        {
            PARSER_CONSUME_PEEKED();
            return create_dict_node(&ctx->arena, NULL, NULL);
        }
        PARSER_SHIFT(tmp, dictionary);
        return tmp;
    }
    extern const char* tokentype_to_content[];
    snprintf(ctx->buffer, sizeof(ctx->buffer),
             "Unexpected token '%s' in expression",
             tokentype_to_content[t.type]);
    PARSE_ERROR(ctx->buffer);
    return NULL;
}
Node* comma_separated_expr(parser* ctx)
{
    // comma_separated_expr -> expr (COMMA expr)*

    Node* list = NULL;  // singly linked list
    size_t len = 0;
    token t;
    PARSER_SHIFT(elem, expr);
    add_slist_elem(&list, elem);
    PARSER_PEEK_TOKEN(t);
    while (t.type == COMMA_TOKEN)
    {
        PARSER_CONSUME_PEEKED();
        PARSER_SHIFT_ASSIGN_RETVAL(elem, expr);
        add_slist_elem(&list, elem);
        PARSER_PEEK_TOKEN(t);
    }
    return list;
}
Node* dictionary(parser* ctx)
{
    // dictionary -> keyval_pair (COMMA keyval_pair)* R_CURLY_BRACKET
    token t;
    PARSER_SHIFT(key, expr);
    PARSER_EXPECT(COLON_TOKEN);
    PARSER_SHIFT(value, expr);
    Node* keys = NULL;
    Node* values = NULL;
    size_t keys_len = 0;
    size_t values_len = 0;
    add_slist_elem(&keys, key);
    add_slist_elem(&values, value);
    PARSER_PEEK_TOKEN(t);
    while (t.type == COMMA_TOKEN)
    {
        PARSER_CONSUME_PEEKED();
        PARSER_SHIFT_ASSIGN_RETVAL(key, expr);
        PARSER_EXPECT(COLON_TOKEN);
        PARSER_SHIFT_ASSIGN_RETVAL(value, expr);
        add_slist_elem(&keys, key);
        add_slist_elem(&values, value);
        PARSER_PEEK_TOKEN(t);
    }
    PARSER_EXPECT(R_CURLY_BRACKET_TOKEN);
    return create_dict_node(&ctx->arena, keys, values);
}
