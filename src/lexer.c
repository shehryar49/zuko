#include "lexer.h"

#include <ctype.h>
#include <float.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "dyn-str.h"
#include "inttypes.h"
#include "misc.h"
#include "token.h"

const char* keywords[] = {
    "var",     "if",    "else",     "while",    "dowhile",   "import",
    "return",  "break", "continue", "function", "nil",       "for",
    "to",      "dto",   "step",     "foreach",  "namespace", "class",
    "extends", "try",   "catch",    "throw",    "yield",     "as",
    "gc",      "and",   "or",       "is",       "true",      "false"};
token_type keyword_types[] = {
    VAR_TOKEN,     IF_TOKEN,        ELSE_TOKEN,  WHILE_TOKEN,    DOWHILE_TOKEN,
    IMPORT_TOKEN,  RETURN_TOKEN,    BREAK_TOKEN, CONTINUE_TOKEN, FUNCTION_TOKEN,
    NIL_TOKEN,     FOR_TOKEN,       TO_TOKEN,    DTO_TOKEN,      STEP_TOKEN,
    FOREACH_TOKEN, NAMESPACE_TOKEN, CLASS_TOKEN, EXTENDS_TOKEN,  TRY_TOKEN,
    CATCH_TOKEN,   THROW_TOKEN,     YIELD_TOKEN, AS_TOKEN,       GC_TOKEN,
    AND_TOKEN,     OR_TOKEN,        IS_TOKEN,    BOOL_TOKEN,     BOOL_TOKEN};

char* MACRO_INT_MAX = NULL;
char* MACRO_INT_MIN = NULL;
char* MACRO_INT64_MAX = NULL;
char* MACRO_INT64_MIN = NULL;
char* MACRO_CLOCKS_PER_SEC = NULL;
char* MACRO_SEEK_CUR = NULL;
char* MACRO_SET_SET = NULL;
char* MACRO_SET_END = NULL;

bool iskeyword(const char* s, size_t len, token* result)
{
    for (size_t k = 0; k < sizeof(keywords) / sizeof(char*); k += 1)
    {
        if (strlen(keywords[k]) == len && strncmp(s, keywords[k], len) == 0)
        {
            result->content = (char*)keywords[k];
            result->type = keyword_types[k];
            return true;
        }
    }
    return false;
}

bool matches(const char* a, const char* b, size_t a_length)
{
    return (strncmp(a, b, a_length) == 0) && strlen(b) == a_length;
}
token make_error_token(size_t ln, const char* content)
{
    token t = {.ln = ln, .content = (char*)content, .type = ERROR_TOKEN};
    return t;
}
static inline char* int64_to_str_on_arena(lexer* ctx, int64_t value)
{
    char buffer[21];
    snprintf(buffer, sizeof(buffer), "%" PRId64, value);
    return alloc_str(ctx->arena, buffer, strlen(buffer));
}
token resolve_macro(lexer* ctx, const char* name, size_t length)
{
    size_t lineno = ctx->line_num;
    if (matches(name, "SEEK_CUR", length))
        return make_token(NUM_TOKEN, int64_to_str_on_arena(ctx, SEEK_CUR),
                          lineno);
    else if (matches(name, "SEEK_SET", length))
        return make_token(NUM_TOKEN, int64_to_str_on_arena(ctx, SEEK_SET),
                          lineno);
    else if (matches(name, "SEEK_END", length))
        return make_token(NUM_TOKEN, int64_to_str_on_arena(ctx, SEEK_END),
                          lineno);
    else if (matches(name, "CLOCKS_PER_SEC", length))
        return make_token(NUM_TOKEN, int64_to_str_on_arena(ctx, CLOCKS_PER_SEC),
                          lineno);
    else if (matches(name, "INT_MIN", length))
        return make_token(NUM_TOKEN, int64_to_str_on_arena(ctx, INT_MIN),
                          lineno);
    else if (matches(name, "INT_MAX", length))
        return make_token(NUM_TOKEN, int64_to_str_on_arena(ctx, INT_MAX),
                          lineno);
    else if (matches(name, "INT64_MIN", length))
        return make_token(NUM_TOKEN, int64_to_str_on_arena(ctx, LLONG_MIN),
                          lineno);
    else if (matches(name, "INT64_MAX", length))
        return make_token(NUM_TOKEN, int64_to_str_on_arena(ctx, LLONG_MAX),
                          lineno);
    // else if(matches(name , "os",length))
    //     return make_token(STRING_TOKEN,strdup(get_os_name()),lineno);
    // else if(matches(name , "version",length))
    //     return make_token(STRING_TOKEN,strdup(ZUKO_VER_STR),lineno);
    // else if(matches(name,"filename",length))
    //    return make_token(STRING_TOKEN,strdup(ctx->filename),lineno);
    // else if(matches(name,"lineno",length))
    //     return make_token(STRING_TOKEN,int64_to_str_on_arena(ctx,
    //     ctx->line_num),lineno);
    else
        return make_error_token(
            ctx->line_num, "Unknown macro");  // to indicate macro not found
}
token STRING(lexer* ctx)
{
    size_t j = ctx->k + 1;
    bool match = false;
    bool escaped = false;
    size_t LN = ctx->line_num;
    dyn_str t;
    dyn_str_init(&t);
    const char* src = ctx->input;
    size_t src_length = ctx->len;

    while (j < src_length)
    {
        char ch = src[j];  // current character
        if (ch == '"')
        {
            if (!escaped)
            {
                match = true;
                j++;
                break;
            }
            escaped = false;
            dyn_str_push(&t, ch);
        }
        else if (ch == '\n')
        {
            dyn_str_push(&t, ch);
            ctx->line_num += 1;
        }
        else if (ch == '\\' && !escaped)
            escaped = true;
        else if (ch == '\\' && escaped)
        {
            dyn_str_push(&t, '\\');
            escaped = false;
        }
        else if (ch == 'a' && escaped)
        {
            dyn_str_push(&t, '\a');
            escaped = false;
        }
        else if (ch == 'r' && escaped)
        {
            dyn_str_push(&t, '\r');
            escaped = false;
        }
        else if (ch == 'n' && escaped)
        {
            dyn_str_push(&t, '\n');
            escaped = false;
        }
        else if (ch == 't' && escaped)
        {
            dyn_str_push(&t, '\t');
            escaped = false;
        }
        else if (ch == 'b' && escaped)
        {
            dyn_str_push(&t, '\b');
            escaped = false;
        }
        else if (ch == 'v' && escaped)
        {
            dyn_str_push(&t, '\v');
            escaped = false;
        }
        else if (src[j] == 'x' && escaped)
        {
            bool hasMoreChars = (j + 2 < src_length);
            bool invalidFirstChar =
                hasMoreChars && (!isalpha(src[j + 1]) && !isdigit(src[j + 1]));
            bool invalidSecondChar =
                hasMoreChars && (!isalpha(src[j + 2]) && !isdigit(src[j + 2]));
            if (invalidFirstChar || invalidSecondChar)
            {
                ctx->k = j + 3;
                return make_error_token(ctx->line_num,
                                        "Expected 2 hex digits after '\\x' ");
            }
            char tmp[] = {src[j + 1], src[j + 2], 0};
            unsigned char ch = 0;  // IMPORTANT hex_to_uint8(tmp);
            dyn_str_push(&t, ch);
            j += 2;
            escaped = false;
        }
        else if (escaped)
            return make_error_token(
                ctx->line_num, "Unknown escape character in string literal");
        else
            dyn_str_push(&t, src[j]);
        j += 1;
    }
    if (!match)
        return make_error_token(ctx->line_num,
                                "Missing '\"' at the end of string literal");
    if (escaped)
        return make_error_token(ctx->line_num,
                                "String has non terminated escape sequence!");

    ctx->k = j;

    char* content = alloc_str(ctx->arena, t.arr, t.length);
    dyn_str_destroy(&t);
    return make_token(STRING_TOKEN, content, ctx->line_num);
}
token MACRO(lexer* ctx)
{
    const char* src = ctx->input;
    size_t src_length = ctx->len;

    if (ctx->k + 1 == src_length)  // last character
        return make_error_token(ctx->line_num, "Unknown macro name");

    size_t j = ctx->k + 1;
    if (!isalpha(src[j]) && src[j] != '_')
    {
        ctx->k = src_length - 1;
        return make_error_token(ctx->line_num, "Invalid macro name");
    }
    size_t begin = j;
    size_t end = begin;
    while (j < src_length)
    {
        if (!isalpha(src[j]) && !isdigit(src[j]) && src[j] != '_') break;
        end = j;
        j += 1;
    }
    size_t macro_name_length = end - begin + 1;
    token tok = resolve_macro(ctx, src + begin, macro_name_length);
    ctx->k = j;
    return tok;
}
token COMMENT(lexer* ctx)
{
    bool multiline = false;
    bool foundEnd = false;
    const char* src = ctx->input;
    size_t src_length = ctx->len;

    if (ctx->k + 1 < src_length && src[ctx->k + 1] == '-') multiline = true;
    size_t j = ctx->k + 1;
    size_t orgLn = ctx->line_num;
    for (; j < src_length; j += 1)
    {
        if (!multiline && src[j] == '\n')
            break;
        else if (multiline && src[j] == '-')
        {
            if (j + 1 < src_length && src[j + 1] == '#')
            {
                foundEnd = true;
                j += 2;
                break;
            }
        }
        if (src[j] == '\n') ctx->line_num++;
    }
    ctx->k = j;
    if (multiline && !foundEnd)
        return make_error_token(orgLn,
                                "Unable to find the end of multiline comment!");
    return lexer_get_token(ctx);  // request a new token and return it
}
token HEX_LITERAL(lexer* ctx)
{
    ctx->k += 1;
    size_t j = ctx->k + 1;
    token i;
    size_t src_length = ctx->len;
    const char* src = ctx->input;
    size_t digits_len = 0;
    char buffer[17] = {0};  // max 16 hex digits allowed (+1 for NULL character)

    while (j < src_length && digits_len < 16)
    {
        char c = src[j];
        if (c >= '0' && c <= '9')
            buffer[digits_len++] = c;
        else if (c >= 'a' && c <= 'z')
            buffer[digits_len++] = c;
        else
            break;
        j += 1;
    }
    ctx->k = j;
    
    if (digits_len == 1 || digits_len == 2)  // byte
    {
        if (digits_len == 1)
        {
            buffer[1] = buffer[0];
            buffer[0] = '0';
            digits_len = 2;
        }
        i.type = NUM_TOKEN;
        i.ln = ctx->line_num;
        i.content = int64_to_str_on_arena(ctx, hex_to_int64(buffer));
        return i;
    }
    else if (digits_len >= 3 && digits_len <= 8)  // int32
    {
        i.type = NUM_TOKEN;
        i.ln = ctx->line_num;
        i.content = int64_to_str_on_arena(ctx, hex_to_int64(buffer));
        return i;
    }
    else if (digits_len > 8 && digits_len <= 16)  // int64
    {
        i.type = NUM_TOKEN;
        i.ln = ctx->line_num;
        i.content = int64_to_str_on_arena(ctx, hex_to_int64(buffer));
        return i;
    }
    return make_error_token(ctx->line_num, "Invalid Syntax");
}
token NUMERIC(lexer* ctx)
{
    const char* src = ctx->input;
    size_t src_length = ctx->len;
    char c = src[ctx->k];

    // hex literal
    if (c == '0' && ctx->k != src_length - 1 && src[ctx->k + 1] == 'x')
        return HEX_LITERAL(ctx);

    size_t j = ctx->k + 1;
    bool decimal = false;
    bool exp = false;
    bool expSign = false;
    char buffer[51] = {c};
    size_t digits_len = 1;
    while (j < src_length && digits_len < 50)
    {
        if (!isdigit(src[j]) && src[j] != '.' && src[j] != 'e' &&
            src[j] != '-' && src[j] != '+')
            break;
        if (src[j] == '.')
        {
            if (decimal || exp) break;
            decimal = true;
        }
        else if (src[j] == 'e')
        {
            if (exp) break;
            exp = true;
        }
        else if (src[j] == '+' || src[j] == '-')
        {
            if (expSign || !exp) break;
            expSign = true;
        }
        buffer[digits_len++] = src[j];
        j += 1;
    }

    if (buffer[digits_len - 1] == 'e')  // digits_len is atleast 1 so we are
    // safe
    {
        buffer[--digits_len] = 0;
        j -= 1;
    }
    token i = {.content = alloc_str(ctx->arena, buffer, digits_len),
               .ln = ctx->line_num,
               .type = (!decimal && !exp) ? NUM_TOKEN : FLOAT_TOKEN};
    ctx->k = j;
    return i;
}
token IDENTIFIER(lexer* ctx)
{
    const char* src = ctx->input;
    size_t src_length = ctx->len;
    size_t j = ctx->k + 1;
    size_t begin = ctx->k;
    while (j < src_length &&
           (isalpha(src[j]) || isdigit(src[j]) || src[j] == '_'))
        j++;
    ctx->k = j;

    size_t identifier_len = j - begin;
    token i = {.ln = ctx->line_num};

    if (iskeyword(src + begin, identifier_len, &i))
    {
    }
    else
    {
        i.type = ID_TOKEN;
        i.content =
            arena_alloc(ctx->arena, sizeof(char) * (identifier_len + 1));
        memcpy(i.content, src + begin, identifier_len);
        i.content[identifier_len] = 0;
    }
    return i;
}
token lexer_get_token(lexer* ctx)
{
    if (ctx->reuse_peeked)
    {
        ctx->reuse_peeked = false;
        ctx->k = ctx->peeked_idx;
        ctx->line_num = ctx->peeked_line_num;
        return ctx->peeked;
    }
    while (true)
    {
        if (ctx->k >= ctx->len) return make_token(END_TOKEN, "end", 0);
        char c = ctx->input[ctx->k];
        if (c == '"')
            return STRING(ctx);
        else if (c == '@')
            return MACRO(ctx);
        else if (c == '#')
            return COMMENT(ctx);
        else if (isdigit(c))
        {
            return NUMERIC(ctx);
        }
        else if (c == '<' && ctx->k + 1 < ctx->len &&
                 ctx->input[ctx->k + 1] == '=')
        {
            ctx->k += 2;
            return make_token(LTE_TOKEN, "<=", ctx->line_num);
        }
        else if (c == '<' && ctx->k + 1 < ctx->len &&
                 ctx->input[ctx->k + 1] == '<')
        {
            ctx->k += 2;
            return make_token(LSHIFT_TOKEN, "<<", ctx->line_num);
        }
        else if (c == '>' && ctx->k + 1 < ctx->len &&
                 ctx->input[ctx->k + 1] == '=')
        {
            ctx->k += 2;
            return make_token(GTE_TOKEN, ">=", ctx->line_num);
        }
        else if (c == '>' && ctx->k + 1 < ctx->len &&
                 ctx->input[ctx->k + 1] == '>')
        {
            ctx->k += 2;
            return make_token(RSHIFT_TOKEN, ">>", ctx->line_num);
        }
        else if (c == '<')
        {
            ctx->k++;
            return make_token(LT_TOKEN, "<", ctx->line_num);
        }
        else if (c == '>')
        {
            ctx->k++;
            return make_token(GT_TOKEN, ">", ctx->line_num);
        }
        else if (c == '.')
        {
            ctx->k++;
            return make_token(DOT_TOKEN, ".", ctx->line_num);
        }
        else if (c == '+' && ctx->k + 1 < ctx->len &&
                 ctx->input[ctx->k + 1] == '=')
        {
            ctx->k += 2;
            return make_token(ADD_EQ_TOKEN, "+=", ctx->line_num);
        }
        else if (c == '-' && ctx->k + 1 < ctx->len &&
                 ctx->input[ctx->k + 1] == '=')
        {
            ctx->k += 2;
            return make_token(SUB_EQ_TOKEN, "-=", ctx->line_num);
        }
        else if (c == '+')
        {
            ctx->k++;
            return make_token(ADD_TOKEN, "+", ctx->line_num);
        }
        else if (c == '-')
        {
            ctx->k++;
            return make_token(SUB_TOKEN, "-", ctx->line_num);
        }
        else if (c == '/' && ctx->k + 1 < ctx->len &&
                 ctx->input[ctx->k + 1] == '=')
        {
            ctx->k += 2;
            return make_token(DIV_EQ_TOKEN, "/=", ctx->line_num);
        }
        else if (c == '/')
        {
            ctx->k++;
            return make_token(DIV_TOKEN, "/", ctx->line_num);
        }
        else if (c == '*' && ctx->k + 1 < ctx->len &&
                 ctx->input[ctx->k + 1] == '=')
        {
            ctx->k += 2;
            return make_token(MUL_EQ_TOKEN, "*=", ctx->line_num);
        }
        else if (c == '*')
        {
            ctx->k++;
            return make_token(MUL_TOKEN, "*", ctx->line_num);
        }
        else if (c == '%' && ctx->k + 1 < ctx->len &&
                 ctx->input[ctx->k + 1] == '=')
        {
            ctx->k += 2;
            return make_token(MOD_EQ_TOKEN, "%=", ctx->line_num);
        }
        else if (c == '%')
        {
            ctx->k++;
            return make_token(MOD_TOKEN, "%", ctx->line_num);
        }
        else if (c == '^')
        {
            ctx->k++;
            return make_token(BITWISE_XOR_TOKEN, "^", ctx->line_num);
        }
        else if (c == '&')
        {
            ctx->k++;
            return make_token(BITWISE_AND_TOKEN, "&", ctx->line_num);
        }
        else if (c == '|')
        {
            ctx->k++;
            return make_token(BITWISE_OR_TOKEN, "|", ctx->line_num);
        }
        else if (c == '~')
        {
            ctx->k++;
            return make_token(COMPLEMENT_TOKEN, "~", ctx->line_num);
        }
        else if (c == '!' && ctx->k + 1 < ctx->len &&
                 ctx->input[ctx->k + 1] == '=')
        {
            ctx->k += 2;
            return make_token(NOT_EQUAL_OP_TOKEN, "!=", ctx->line_num);
        }
        else if (c == '!')
        {
            ctx->k++;
            return make_token(NOT_TOKEN, "!", ctx->line_num);
        }
        else if (c == '=' && ctx->k + 1 < ctx->len &&
                 ctx->input[ctx->k + 1] == '=')
        {
            ctx->k += 2;
            return make_token(EQUAL_OP_TOKEN, "==", ctx->line_num);
        }
        else if (c == '=')
        {
            ctx->k++;
            return make_token(EQ_TOKEN, "=", ctx->line_num);
        }
        else if (c == '(' && ++ctx->k)
            return make_token(LParen_TOKEN, "(", ctx->line_num);
        else if (c == ')' && ++ctx->k)
            return make_token(RParen_TOKEN, ")", ctx->line_num);
        else if (c == '[' && ++ctx->k)
            return make_token(BEGIN_LIST_TOKEN, "[", ctx->line_num);
        else if (c == ']' && ++ctx->k)
            return make_token(END_LIST_TOKEN, "]", ctx->line_num);
        else if (c == '{' && ++ctx->k)
            return make_token(L_CURLY_BRACKET_TOKEN, "{", ctx->line_num);
        else if (c == '}' && ++ctx->k)
            return make_token(R_CURLY_BRACKET_TOKEN, "}", ctx->line_num);
        else if (isalpha(c) || c == '_')
            return IDENTIFIER(ctx);
        else if (c == ',' && ++ctx->k)
            return make_token(COMMA_TOKEN, ",", ctx->line_num);
        else if (c == ':' && ctx->k + 1 < ctx->len &&
                 ctx->input[ctx->k + 1] == ':')
        {
            ctx->k += 2;
            return make_token(NAMESPACE_MEMB_TOKEN, "::", ctx->line_num);
        }
        else if (c == ':' && ++ctx->k)
            return make_token(COLON_TOKEN, ":", ctx->line_num);
        else if (c == '\n' && ++ctx->k)
        {
            ctx->line_num++;
            ctx->col_offset = ctx->k;
            return make_token(NEWLINE_TOKEN, "\n", ctx->line_num);
        }
        else if (c == '\t' || c == ' ' || c == '\r')
            ctx->k++;  // do nothing
        else
        {
            snprintf(ctx->buffer, 200, "Illegal character %c (ascii %d)", c, c);
            return make_error_token(ctx->line_num, ctx->buffer);
        }
    }
    return make_token(END_TOKEN, "$", 0);
}
token lexer_peek_token(lexer* ctx)
{
    if (ctx->reuse_peeked) return ctx->peeked;
    size_t oldk = ctx->k;
    size_t old_linenum = ctx->line_num;
    ctx->peeked = lexer_get_token(ctx);
    ctx->reuse_peeked = true;
    ctx->peeked_idx = ctx->k;  // next token starts from here
    ctx->k = oldk;
    ctx->peeked_line_num = ctx->line_num;
    ctx->line_num = old_linenum;

    return ctx->peeked;
}
void lexer_move_past_peeked(lexer* ctx)
{
    ctx->k = ctx->peeked_idx;
    ctx->line_num = ctx->peeked_line_num;
    ctx->reuse_peeked = false;
}
void lexer_set_source(lexer* ctx, const char* src)
{
    ctx->input = src;
    ctx->line_num = 1;
    ctx->len = strlen(src);
    ctx->k = 0;
    ctx->reuse_peeked = false;
    ctx->col_offset = 0;
}
/*void lexer_reset(lexer* ctx, const char* src, size_t len, size_t start, size_t
line_num)
{
    ctx->input = src;
    ctx->line_num = line_num;
    ctx->len = len;
    ctx->k = start;
    ctx->reuse_peeked = false;
    ctx->col_offset = 0;
}

void lexer_cleanup(lexer* ctx)
{
    free(ctx);
}*/
