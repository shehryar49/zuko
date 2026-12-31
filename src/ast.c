#include "ast.h"

#include <stdio.h>
#include <stdlib.h>

const char* NodeTypeNames[] = {
    "var", "import", "importas", "assign", "memb", "WHILE", "DOWHILE", "FOR",
    "DFOR",
    "decl",  // used with FOR loop to tell if loop control variable should be
    // declared or not
    // i.e for(var i=0 to 10 step 1)
    "nodecl", "FOREACH", "NAMESPACE", "IF", "IFELSE", "IFELIF", "IFELIFELSE",
    "THROW", "TRYCATCH", "FUNC", "CORO", "CLASS", "EXTCLASS", "RETURN",
    "EOP",  // end of "program", also marks the end of tree
    "YIELD", "BREAK", "CONTINUE", "call", "args", "line", "gc", "file", "end",
    "add", "sub", "mul", "div", "mod", "XOR", "lshift", "rshift", "bitwiseand",
    "bitwiseor", "AND", "OR", "IS", "lt", "gt", "lte", "gte", "equal", "noteq",
    "neg", "complement", "NOT", "index", "dict", "list", "NUM", "FLOAT", "NIL",
    "STR", "BOOL", "BYTE", "ID", "conditions", "program", "block"};

#define NODE_INIT(x) ((Node*)x)->next = NULL;

void block_add_stmt(BlockNode* b, Node* child)
{
    if (b->stmt_list == NULL && b->stmt_list == NULL)
    {
        b->stmt_list = child;
        b->stmt_list_tail = child;
        return;
    }
    b->stmt_list_tail->next = child;
    b->stmt_list_tail = child;
}

void add_slist_elem(Node** slistp, void* child)
{
    Node* slist = *slistp;
    if (!slist)
    {
        *slistp = child;
        return;
    }
    Node* p = slist;
    Node* second_last = p;
    while (p)
    {
        second_last = p;
        p = p->next;
    }
    second_last->next = child;
}

BlockNode* create_block_node(arena* a)
{
    BlockNode* b = arena_alloc(a, sizeof(BlockNode));
    if (!b) return NULL;
    *b = (BlockNode){.stmt_list_tail = NULL,
                     .stmt_list = NULL,
                     .base.type = block_node,
                     .base.next = NULL};
    return b;
}

VarNode* create_var_node(arena* a, char* name, Node* val, size_t line)
{
    VarNode* v = arena_alloc(a, sizeof(VarNode));
    if (!v) return NULL;
    v->base.type = var_node;
    v->base.next = NULL;
    v->name = name;  // this node now owns this dynamically allocated memory, it
    // will be free upon node deletion
    v->value = val;
    v->line = line;

    return v;
}

TryCatchNode* create_trycatch_node(arena* a, char* vname, BlockNode* tryblock,
                                   BlockNode* catchblock, size_t line)
{
    TryCatchNode* t = arena_alloc(a, sizeof(TryCatchNode));
    if (!t) return t;
    t->base.type = trycatch_node;
    t->base.next = NULL;
    t->caught_var_name = vname;
    t->tryblock = (BlockNode*)tryblock;
    t->catchblock = (BlockNode*)catchblock;
    return t;
}

ReturnNode* create_return_node(arena* a, Node* value, size_t line)
{
    ReturnNode* r = arena_alloc(a, sizeof(ReturnNode));
    if (!r) return r;
    r->base.type = return_node;
    r->base.next = NULL;
    r->val = value;
    r->line = line;
    return r;
}

ThrowNode* create_throw_node(arena* a, Node* value, size_t line)
{
    ThrowNode* r = arena_alloc(a, sizeof(ThrowNode));
    if (!r) return r;
    r->base.type = throw_node;
    r->base.next = NULL;
    r->val = value;
    r->line = line;
    return r;
}

Node* create_break_node(arena* a, size_t line)
{
    BreakNode* r = arena_alloc(a, sizeof(BreakNode));
    if (!r) return NULL;
    *r = (BreakNode){.base.type = break_node, .base.next = NULL, .line = line};
    return (Node*)r;
}
Node* create_continue_node(arena* a, size_t line)
{
    ContinueNode* r = arena_alloc(a, sizeof(ContinueNode));
    if (!r) return NULL;
    *r = (ContinueNode){
        .base.type = continue_node, .base.next = NULL, .line = line};
    return (Node*)r;
}

ImportNode* create_import_node(arena* a, char* name, size_t line)
{
    ImportNode* i = arena_alloc(a, sizeof(ImportNode));
    if (!i) return i;
    i->base.type = return_node;
    i->base.next = NULL;
    i->name = name;
    i->line = line;
    return i;
}
IfNode* create_if_node(arena* a)
{
    IfNode* i = arena_alloc(a, sizeof(IfNode));
    if (!i) return NULL;
    i->base.type = if_node;
    i->base.next = NULL;
    i->elif_blocks = NULL;
    i->elif_conditions = NULL;
    i->elseblock = NULL;
    i->if_block = NULL;
    i->if_condition = NULL;
    return i;
}
ForNode* create_for_node(arena* a, char* vname, bool decl_lcv, bool dto, Node* start,
                         Node* end, Node* step, BlockNode* body, size_t line)
{
    ForNode* f = arena_alloc(a, sizeof(ForNode));
    if (!f) return f;
    f->base.type = for_node;
    f->base.next = NULL;
    f->start = start;
    f->end = end;
    f->step = step;
    f->line = line;
    f->body = body;
    f->decl_lcv = decl_lcv;
    f->lcv_name = vname;
    f->dto_loop  = dto;
    return f;
}
WhileNode* create_while_node(arena* a, Node* condition, BlockNode* body,
                             size_t line)
{
    WhileNode* w = arena_alloc(a, sizeof(WhileNode));
    if (!w) return NULL;
    *w = (WhileNode){.base.type = while_node,
                     .base.next = NULL,
                     .body = body,
                     .condition = condition,
                     .line = line};
    return w;
}
WhileNode* create_dowhile_node(arena* a, Node* condition, BlockNode* body,
                               size_t line)
{
    WhileNode* w = arena_alloc(a, sizeof(WhileNode));
    if (!w) return NULL;
    *w = (WhileNode){.base.type = dowhile_node,
                     .base.next = NULL,
                     .body = body,
                     .condition = condition,
                     .line = line};
    return w;
}
ForEachNode* create_foreach_node(arena* a, char* vname, Node* iterable,
                                 BlockNode* body, size_t line)
{
    ForEachNode* f = arena_alloc(a, sizeof(ForEachNode));
    if (!f) return NULL;
    *f = (ForEachNode){.base.type = foreach_node,
                       .base.next = NULL,
                       .body = body,
                       .iterable = iterable,
                       .lcv = vname};
    return f;
}
NamespaceNode* create_namespace_node(arena* a, char* name, BlockNode* block,
                                     size_t line)
{
    NamespaceNode* n = arena_alloc(a, sizeof(NamespaceNode));
    if (!n) return NULL;
    *n = (NamespaceNode){.base.type = namespace_node,
                         .base.next = NULL,
                         .body = block,
                         .name = name,
                         .line = line};
    return n;
}
ClassNode* create_class_node(arena* a, char* name, BlockNode* block,
                             size_t line)
{
    ClassNode* n = arena_alloc(a, sizeof(ClassNode));
    if (!n) return NULL;
    *n = (ClassNode){.base.type = class_node,
                     .base.next = NULL,
                     .body = block,
                     .name = name,
                     .line = line};
    return n;
}

FileNode* create_file_node(arena* a, const char* filename, BlockNode* block)
{
    FileNode* f = arena_alloc(a, sizeof(FileNode));
    if (!f) return f;
    f->base.type = file_node;
    f->base.next = NULL;
    f->filename = filename;
    f->block = (BlockNode*)block;
    return f;
}
Node* create_no_op_node(arena* a)
{
    Node* n = arena_alloc(a, sizeof(Node));
    if (!n) return NULL;
    n->type = no_op_node;
    n->next = NULL;
    return n;
}
FuncNode* create_func_node(arena* a, char* name, FuncArgNode* args,
                           BlockNode* body, size_t line)
{
    FuncNode* f = arena_alloc(a, sizeof(FuncNode));
    if (!f) return NULL;
    *f = (FuncNode){.base.type = func_node,
                    .base.next = NULL,
                    .line = line,
                    .body = body,
                    .name = name,
                    .args = args};
    return f;
}
FuncArgNode* create_func_arg_node(arena* a, char* name, Node* value)
{
    FuncArgNode* f = arena_alloc(a, sizeof(FuncArgNode));
    if (!f) return f;
    *f = (FuncArgNode){.base.type = func_arg_node,
                       .base.next = NULL,
                       .name = name,
                       .default_value = value};
    return f;
}

AssignNode* create_assign_node(arena* a, Node* lhs, Node* rhs, size_t line)
{
    AssignNode* n = arena_alloc(a, sizeof(AssignNode));
    if (!n) return NULL;
    n->base.type = assign_node;
    n->base.next = NULL;
    n->lhs = lhs;
    n->rhs = rhs;
    n->line = line;
    return n;
}

AssignNode* create_assign_add_node(arena* a, Node* lhs, Node* rhs, size_t line)
{
    AssignNode* n = arena_alloc(a, sizeof(AssignNode));
    if (!n) return NULL;
    n->base.type = assign_add_node;
    n->base.next = NULL;
    n->lhs = lhs;
    n->rhs = rhs;
    n->line = line;
    return n;
}

AssignNode* create_assign_sub_node(arena* a, Node* lhs, Node* rhs, size_t line)
{
    AssignNode* n = arena_alloc(a, sizeof(AssignNode));
    if (!n) return NULL;
    n->base.type = assign_sub_node;
    n->base.next = NULL;
    n->lhs = lhs;
    n->rhs = rhs;
    n->line = line;
    return n;
}

AssignNode* create_assign_div_node(arena* a, Node* lhs, Node* rhs, size_t line)
{
    AssignNode* n = arena_alloc(a, sizeof(AssignNode));
    if (!n) return NULL;
    n->base.type = assign_div_node;
    n->base.next = NULL;
    n->lhs = lhs;
    n->rhs = rhs;
    n->line = line;
    return n;
}

AssignNode* create_assign_mul_node(arena* a, Node* lhs, Node* rhs, size_t line)
{
    AssignNode* n = arena_alloc(a, sizeof(AssignNode));
    if (!n) return NULL;
    n->base.type = assign_mul_node;
    n->base.next = NULL;
    n->lhs = lhs;
    n->rhs = rhs;
    n->line = line;
    return n;
}

CallNode* create_call_node(arena* a, Node* fn, Node* args, size_t line_num)
{
    CallNode* n = arena_alloc(a, sizeof(CallNode));
    if (!n) return NULL;
    *n = (CallNode){
        .base.next = NULL, .base.type = call_node, .fn = fn, .args = args, .line = line_num};
    return n;
}

// Expressions
Node* create_byte_node(arena* a, char* content)
{
    ByteNode* n = arena_alloc(a, sizeof(ByteNode));
    if (!n) return (Node*)n;
    n->val = content;
    n->base.type = byte_node;
    n->base.next = NULL;
    return (Node*)n;
}
Node* create_id_node(arena* a, char* content)
{
    IdNode* n = arena_alloc(a, sizeof(IdNode));
    if (!n) return (Node*)n;
    n->val = content;
    n->base.type = id_node;
    n->base.next = NULL;
    return (Node*)n;
}
Node* create_str_node(arena* a, char* content)
{
    StrNode* n = arena_alloc(a, sizeof(StrNode));
    if (!n) return (Node*)n;
    n->val = content;
    n->base.type = str_node;
    n->base.next = NULL;
    return (Node*)n;
}
Node* create_num_node(arena* a, char* content)
{
    NumNode* n = arena_alloc(a, sizeof(NumNode));
    if (!n) return (Node*)n;
    n->val = content;
    n->base.type = num_node;
    n->base.next = NULL;
    return (Node*)n;
}
Node* create_float_node(arena* a, char* content)
{
    FloatNode* n = arena_alloc(a, sizeof(FloatNode));
    if (!n) return NULL;
    n->val = content;
    n->base.type = float_node;
    n->base.next = NULL;
    return (Node*)n;
}
Node* create_bool_node(arena* a, bool value)
{
    BoolNode* n = arena_alloc(a, sizeof(BoolNode));
    if (!n) return (Node*)n;
    n->value = value;
    n->base.type = bool_node;
    n->base.next = NULL;
    ((Node*)n)->next = NULL;
    return (Node*)n;
}
Node* create_nil_node(arena* a)
{
    Node* n = arena_alloc(a, sizeof(Node));
    if (!n) return NULL;
    n->type = nil_node;
    n->next = NULL;
    return (Node*)n;
}

Node* create_list_node(arena* a, Node* values)
{
    ListNode* n = arena_alloc(a, sizeof(ListNode));
    if (!n) return (Node*)n;
    n->elems = values;
    n->base.type = list_node;
    n->base.next = NULL;
    return (Node*)n;
}

Node* create_binop_node(arena* a, NodeType type, Node* lhs, Node* rhs)
{
    BinOpNode* n = arena_alloc(a, sizeof(BinOpNode));
    if (!n) return (Node*)n;
    n->base.type = type;
    n->base.next = NULL;
    n->lhs = lhs;
    n->rhs = rhs;
    return (Node*)n;
}
Node* create_unaryop_node(arena* a, NodeType type, Node* value)
{
    UnaryOpNode* n = arena_alloc(a, sizeof(UnaryOpNode));
    if (!n) return (Node*)n;
    n->base.type = type;
    n->base.next = NULL;
    n->val = value;
    return (Node*)n;
}

Node* create_dict_node(arena* a, Node* keys, Node* values)
{
    DictNode* n = arena_alloc(a, sizeof(DictNode));
    if (!n) return (Node*)n;
    n->base.type = dict_node;
    n->base.next = NULL;
    n->keys = keys;
    n->values = values;
    return (Node*)n;
}

void delete_ast(Node* n) {}

typedef void (*ast_printer)(Node*, int);

#define PRINT_SPACES(spaces) \
    for (int i = 1; i <= spaces; i++) fputc(' ', stdout);
#define CALL_PRINTER(n) (printers[((Node*)n)->type])((Node*)n, spaces + 2);
#define CALL_PRINTER_SLIST(list) \
    it = list;                   \
    while (it)                   \
    {                            \
        CALL_PRINTER(it);        \
        it = it->next;           \
    }
ast_printer printers[] = {print_var_node,
                          print_not_implemented,  // import_node
                          print_not_implemented,  // importas_node
                          print_not_implemented,  // assign_node
                          print_memb_node,  // memb_node
                          print_while_node,  // while_node
                          print_dowhile_node,  // dowhile_node
                          print_not_implemented,  // for_node
                          print_not_implemented,  // dfor_node//down to for loop
                          print_not_implemented,  // foreach_node
                          print_namespace_node,  // namespace_node
                          print_if_node,  // if_node
                          print_not_implemented,  // throw_node
                          print_not_implemented,  // trycatch_node
                          print_func_node,  // func_node
                          print_not_implemented,  // coro_node
                          print_not_implemented,  // class_node
                          print_not_implemented,  // extclass_node
                          print_not_implemented,  // return_node
                          print_not_implemented,  // yield_node
                          print_not_implemented,  // break_node
                          print_not_implemented,  // continue_node
                          print_call_node,  // call_node
                          print_not_implemented,  // line_node
                          print_not_implemented,  // gc_node
                          print_file_node,  // file_node
                          print_not_implemented,  // end_node
                          print_not_implemented,  // binop_node
                          print_not_implemented,  // unaryop_node
                          print_add_node,  // add_node
                          print_sub_node,  // sub_node
                          print_mul_node,  // mul_node
                          print_div_node,  // div_node
                          print_not_implemented,  // mod_node
                          print_not_implemented,  // xor_node
                          print_not_implemented,  // lshift_node
                          print_not_implemented,  // rshift_node
                          print_not_implemented,  // bitwiseand_node
                          print_not_implemented,  // bitwiseor_node
                          print_not_implemented,  // and_node
                          print_not_implemented,  // or_node
                          print_not_implemented,  // is_node
                          print_not_implemented,  // lt_node
                          print_not_implemented,  // gt_node
                          print_not_implemented,  // lte_node
                          print_not_implemented,  // gte_node
                          print_not_implemented,  // equal_node
                          print_not_implemented,  // noteq_node
                          print_not_implemented,  // neg_node
                          print_not_implemented,  // complement_node
                          print_not_implemented,  // not_node
                          print_not_implemented,  // index_node
                          print_dict_node,  // dict_node
                          print_list_node,  // list_node
                          print_num_node,
                          print_not_implemented,  // float_node
                          print_not_implemented,  // nil_node
                          print_str_node,  // str_node
                          print_bool_node,  // bool_node
                          print_not_implemented,  // byte_node
                          print_id_node,  // id_node
                          print_not_implemented,  // program_node
                          print_block_node,  // block_node
                          print_not_implemented,  // assign_add_node
                          print_not_implemented,  // assign_sub_node
                          print_not_implemented,  // assign_div_node
                          print_not_implemented,  // assign_mul_node
                          print_not_implemented, print_nop_node};
void print_ast(Node* n, int spaces)
{
    if (!n) return;
    CALL_PRINTER(n);
}
void print_not_implemented(Node* n, int spaces)
{
    PRINT_SPACES(spaces);
    puts("<NotImplemented>");
}
void print_var_node(Node* n, int spaces)
{
    // n->type already checked by caller
    VarNode* v = (VarNode*)n;
    PRINT_SPACES(spaces);
    printf("|var %s\n", v->name);
    PRINT_SPACES(spaces + 2);
    printf("|line %ld\n", v->line);
    CALL_PRINTER(v->value);
}
void print_block_node(Node* n, int spaces)
{
    BlockNode* b = (BlockNode*)n;
    PRINT_SPACES(spaces);
    puts("|block");
    Node* p = b->stmt_list;
    while (p)
    {
        CALL_PRINTER(p)
        p = p->next;
    }
}
void print_while_node(Node* n, int spaces)
{
    WhileNode* w = (WhileNode*)n;
    PRINT_SPACES(spaces);
    puts("|while");
    CALL_PRINTER(w->condition);
    CALL_PRINTER(w->body);
}

void print_dowhile_node(Node* n, int spaces)
{
    WhileNode* w = (WhileNode*)n;
    PRINT_SPACES(spaces);
    puts("|dowhile");
    CALL_PRINTER(w->condition);
    CALL_PRINTER(w->body);
}
void print_namespace_node(Node* n, int spaces)
{
    NamespaceNode* nm = (NamespaceNode*)n;
    PRINT_SPACES(spaces);
    printf("|namespace %s\n", nm->name);
    PRINT_SPACES(spaces + 2);
    printf("|line %zu\n", nm->line);
    CALL_PRINTER(nm->body);
}
void print_func_node(Node* n, int spaces)
{
    FuncNode* f = (FuncNode*)n;
    PRINT_SPACES(spaces);
    printf("|func %s\n", f->name);
    PRINT_SPACES(spaces + 2);
    printf("|line %zu\n", f->line);
    PRINT_SPACES(spaces + 2);
    printf("|args\n");
    (printers[f->args->base.type])((Node*)f->args, spaces + 4);
    CALL_PRINTER(f->body);
}
void print_nop_node(Node* n, int spaces)
{
    PRINT_SPACES(spaces);
    puts("|nop");
}
void print_file_node(Node* n, int spaces)
{
    FileNode* f = (FileNode*)n;
    PRINT_SPACES(spaces);
    printf("|file %s\n", f->filename);
    CALL_PRINTER(f->block);
}
void print_call_node(Node* n, int spaces)
{
    CallNode* c = (CallNode*)n;
    PRINT_SPACES(spaces);
    puts("|call");
    CALL_PRINTER(c->fn);
    Node* it;
    CALL_PRINTER_SLIST(c->args);
}
void print_if_node(Node* n, int spaces)
{
    IfNode* i = (IfNode*)n;
    Node* it;
    PRINT_SPACES(spaces);
    puts("|if");
    CALL_PRINTER(i->if_condition);
    CALL_PRINTER(i->if_block);
    if(i->elif_conditions && i->elif_blocks)
    {
        CALL_PRINTER_SLIST(i->elif_conditions);
        CALL_PRINTER_SLIST(i->elif_blocks);
    }
    if(i->elseblock)
        CALL_PRINTER(i->elseblock);
}
void print_list_node(Node* n, int spaces)
{
    ListNode* l = (ListNode*)n;
    PRINT_SPACES(spaces);
    puts("|list");
    Node* it;
    CALL_PRINTER_SLIST(l->elems);
}
void print_dict_node(Node* n, int spaces)
{
    DictNode* d = (DictNode*)n;
    PRINT_SPACES(spaces);
    puts("|dict");
    Node* k = d->keys;
    Node* v = d->values;
    while(k && v)
    {
        CALL_PRINTER(k);
        CALL_PRINTER(v);
        k = k->next;
        v = v->next;
    }
}
void print_num_node(Node* n, int spaces)
{
    NumNode* p = (NumNode*)n;
    PRINT_SPACES(spaces);
    printf("|num: %s\n", p->val);
}
void print_str_node(Node* n, int spaces)
{
    StrNode* p = (StrNode*)n;
    PRINT_SPACES(spaces);
    printf("|str: %s\n", p->val);
}
void print_id_node(Node* n, int spaces)
{
    IdNode* p = (IdNode*)n;
    PRINT_SPACES(spaces);
    printf("|id: %s\n", p->val);
}

void print_memb_node(Node* n, int spaces)
{
    BinOpNode* a = (BinOpNode*)n;
    PRINT_SPACES(spaces);
    puts("|memb");
    CALL_PRINTER(a->lhs);
    CALL_PRINTER(a->rhs);
}
void print_add_node(Node* n, int spaces)
{
    BinOpNode* a = (BinOpNode*)n;
    PRINT_SPACES(spaces);
    puts("|add");
    CALL_PRINTER(a->lhs);
    CALL_PRINTER(a->rhs);
}
void print_sub_node(Node* n, int spaces)
{
    BinOpNode* a = (BinOpNode*)n;
    PRINT_SPACES(spaces);
    puts("|sub");
    CALL_PRINTER(a->lhs);
    CALL_PRINTER(a->rhs);
}
void print_mul_node(Node* n, int spaces)
{
    BinOpNode* a = (BinOpNode*)n;
    PRINT_SPACES(spaces);
    puts("|mul");
    CALL_PRINTER(a->lhs);
    CALL_PRINTER(a->rhs);
}
void print_div_node(Node* n, int spaces)
{
    BinOpNode* a = (BinOpNode*)n;
    PRINT_SPACES(spaces);
    puts("|div");
    CALL_PRINTER(a->lhs);
    CALL_PRINTER(a->rhs);
}
void print_bool_node(Node* n, int spaces)
{
    BoolNode* b = (BoolNode*)n;
    PRINT_SPACES(spaces);
    puts((b->value) ? "|true" : "|false");
}
