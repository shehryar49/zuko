#ifndef ZUKO_AST_H_
#define ZUKO_AST_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "arena.h"

typedef enum NodeType
{
    var_node,
    import_node,
    importas_node,
    assign_node,
    memb_node,
    while_node,
    dowhile_node,
    for_node,
    dfor_node,  // down to for loop
    foreach_node,
    namespace_node,
    if_node,
    throw_node,
    trycatch_node,
    func_node,
    coro_node,
    class_node,
    extclass_node,
    return_node,  // RETURN name collides with some name in libreadline
    yield_node,
    break_node,
    continue_node,
    call_node,
    line_node,
    gc_node,
    file_node,
    end_node,
    binop_node,
    unaryop_node,
    add_node,
    sub_node,
    mul_node,
    div_node,
    mod_node,
    xor_node,
    lshift_node,
    rshift_node,
    bitwiseand_node,
    bitwiseor_node,
    and_node,
    or_node,
    is_node,
    lt_node,
    gt_node,
    lte_node,
    gte_node,
    equal_node,
    noteq_node,
    neg_node,
    complement_node,
    not_node,
    index_node,
    dict_node,
    list_node,
    num_node,
    float_node,
    nil_node,
    str_node,
    bool_node,
    byte_node,
    id_node,
    program_node,
    block_node,
    assign_add_node,
    assign_sub_node,
    assign_div_node,
    assign_mul_node,
    func_arg_node,
    no_op_node
} NodeType;
// No oop nonsense

typedef struct Node
{
    NodeType type;
    struct Node* next;
} Node;

typedef struct BlockNode
{
    Node base;
    struct Node* stmt_list;
    struct Node* stmt_list_tail;
} BlockNode;

typedef struct VarNode
{
    Node base;
    char* name;
    Node* value;
    size_t line;
} VarNode;

typedef struct ListNode
{
    Node base;
    struct Node* elems;
    size_t elems_list_size;
} ListNode;

typedef struct BinOpNode
{
    Node base;
    Node* lhs;
    Node* rhs;
} BinOpNode;

typedef struct UnaryOpNode
{
    Node base;
    Node* val;
} UnaryOpNode;

typedef struct NumNode
{
    Node base;
    char* val;
} NumNode;

typedef struct FloatNode
{
    Node base;
    char* val;
} FloatNode;

typedef struct ByteNode
{
    Node base;
    char* val;
} ByteNode;

typedef struct StrNode
{
    Node base;
    char* val;
} StrNode;

typedef struct IdNode
{
    Node base;
    char* val;
} IdNode;

typedef struct DictNode
{
    Node base;
    Node* keys;
    Node* values;
} DictNode;

typedef struct TryCatchNode
{
    Node base;
    BlockNode* tryblock;
    char* caught_var_name;
    BlockNode* catchblock;
} TryCatchNode;

typedef struct ThrowNode
{
    Node base;
    Node* val;
    size_t line;
} ThrowNode;

typedef struct ReturnNode
{
    Node base;
    Node* val;
    size_t line;
} ReturnNode;

typedef struct ImportNode
{
    Node base;
    char* name;
    size_t line;
} ImportNode;

typedef struct ForNode
{
    Node base;
    bool dto_loop;
    bool decl_lcv;
    char* lcv_name;  // loop control variable name
    Node* start;
    Node* end;
    Node* step;
    size_t line;
    BlockNode* body;
} ForNode;

typedef struct WhileNode
{
    Node base;
    Node* condition;
    BlockNode* body;
    size_t line;
} WhileNode;

typedef struct AssignNode
{
    Node base;
    Node* lhs;
    Node* rhs;
    size_t line;
} AssignNode;

typedef struct ContinueNode
{
    Node base;
    size_t line;
} ContinueNode;

typedef struct BreakNode
{
    Node base;
    size_t line;
} BreakNode;

typedef struct FileNode
{
    Node base;
    const char* filename;
    BlockNode* block;
} FileNode;

typedef struct ForEachNode
{
    Node base;
    char* lcv;
    Node* iterable;
    BlockNode* body;
} ForEachNode;

typedef struct NamespaceNode
{
    Node base;
    char* name;
    BlockNode* body;
    size_t line;
} NamespaceNode;

typedef struct BoolNode
{
    Node base;
    bool value;
} BoolNode;

typedef struct ClassNode
{
    Node base;
    char* name;
    BlockNode* body;
    size_t line;
} ClassNode;

typedef struct FuncArgNode
{
    Node base;
    char* name;
    Node* default_value;
} FuncArgNode;

typedef struct FuncNode
{
    Node base;
    char* name;
    size_t line;
    FuncArgNode* args;  // singly linked list of args
    BlockNode* body;
} FuncNode;

typedef struct IfNode
{
    Node base;
    Node* if_condition;     // mandatory
    BlockNode* if_block;    // mandatory
    Node* elif_conditions;  // slist (optional)
    Node* elif_blocks;      // slist (optional)
    BlockNode* elseblock;   // optional
} IfNode;

typedef struct ConditionsNode
{
    Node base;
} ConditionsNode;

typedef struct CallNode
{
    Node base;
    Node* fn;
    Node* args;  // linked list of arguments
    size_t line;
} CallNode;

BlockNode* create_block_node(arena* a);
// Statements
VarNode* create_var_node(arena*, char* name, Node* val, size_t line);
AssignNode* create_assign_node(arena*, Node* lhs, Node* rhs, size_t line);
AssignNode* create_assign_add_node(arena*, Node* lhs, Node* rhs, size_t line);
AssignNode* create_assign_sub_node(arena*, Node* lhs, Node* rhs, size_t line);
AssignNode* create_assign_mul_node(arena*, Node* lhs, Node* rhs, size_t line);
AssignNode* create_assign_div_node(arena*, Node* lhs, Node* rhs, size_t line);
TryCatchNode* create_trycatch_node(arena*, char* vname, BlockNode* tryblock,
                                   BlockNode* catchblock, size_t line);
ReturnNode* create_return_node(arena*, Node* value, size_t line);
ThrowNode* create_throw_node(arena*, Node* value, size_t line);
ImportNode* create_import_node(arena*, char* name, size_t line);
Node* create_continue_node(arena*, size_t line);
Node* create_break_node(arena*, size_t line);
ForNode* create_for_node(arena*, char* vname, bool decl_lcv, bool dto, Node* start,
                         Node* end, Node* step, BlockNode* body, size_t line);
ForEachNode* create_foreach_node(arena*, char* vname, Node* iterable,
                                 BlockNode* body, size_t line);
FileNode* create_file_node(arena*, const char* filename, BlockNode* block);
NamespaceNode* create_namespace_node(arena*, char* name, BlockNode* block,
                                     size_t line);
ClassNode* create_class_node(arena*, char* name, BlockNode* block, size_t line);
WhileNode* create_dowhile_node(arena*, Node* condition, BlockNode* block,
                               size_t line);
WhileNode* create_while_node(arena*, Node* condition, BlockNode* block,
                             size_t line);
FuncArgNode* create_func_arg_node(arena*, char* name, Node* value);
FuncNode* create_func_node(arena*, char* name, FuncArgNode* args,
                           BlockNode* body, size_t line);
IfNode* create_if_node(arena*);
Node* create_no_op_node(arena*);
// Expressions
Node* create_binop_node(arena*, NodeType op, Node* lhs, Node* rhs);
Node* create_unaryop_node(arena*, NodeType op, Node* val);
Node* create_id_node(arena*, char* content);
Node* create_num_node(arena*, char* content);
Node* create_float_node(arena*, char* content);
Node* create_byte_node(arena*, char* content);
Node* create_str_node(arena*, char* content);
Node* create_bool_node(arena*, bool value);
Node* create_dict_node(arena*, Node* keys, Node* values);
Node* create_list_node(arena*, Node* values);
Node* create_nil_node(arena*);
CallNode* create_call_node(arena*, Node* fn, Node* args, size_t line_num);

// AST printers
void print_not_implemented(Node*, int);
void print_var_node(Node*, int);
void print_block_node(Node*, int);
void print_while_node(Node*, int);
void print_dowhile_node(Node*, int);
void print_call_node(Node*, int);
void print_memb_node(Node*, int);
void print_add_node(Node*, int);
void print_sub_node(Node*, int);
void print_div_node(Node*, int);
void print_mul_node(Node*, int);
void print_num_node(Node*, int);
void print_id_node(Node*, int);
void print_if_node(Node*, int);
void print_file_node(Node*, int);
void print_func_node(Node*, int);
void print_nop_node(Node*, int);
void print_dict_node(Node*, int);
void print_list_node(Node*, int);
void print_namespace_node(Node*, int);
void print_bool_node(Node*, int);
void print_str_node(Node*, int);
// Helpers
void block_add_stmt(BlockNode*, Node*);
void add_slist_elem(Node**, void*);
void print_ast(Node*, int);

#endif
