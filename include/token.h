/*MIT License

Copyright (c) 2022 Shahryar Ahmad

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.*/
#ifndef TOKEN_H_
#define TOKEN_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdlib.h>

    typedef enum token_type
    {
        ID_TOKEN,
        STRING_TOKEN,
        NUM_TOKEN,
        FLOAT_TOKEN,
        COMMA_TOKEN,
        COLON_TOKEN,
        L_CURLY_BRACKET_TOKEN,
        R_CURLY_BRACKET_TOKEN,
        LParen_TOKEN,
        RParen_TOKEN,
        BEGIN_LIST_TOKEN,
        END_LIST_TOKEN,
        ADD_TOKEN,
        SUB_TOKEN,
        DIV_TOKEN,
        MUL_TOKEN,
        MOD_TOKEN,
        AND_TOKEN,
        LT_TOKEN,
        GT_TOKEN,
        LTE_TOKEN,
        GTE_TOKEN,
        OR_TOKEN,
        NOT_TOKEN,
        BITWISE_OR_TOKEN,
        BITWISE_AND_TOKEN,
        BITWISE_XOR_TOKEN,
        LSHIFT_TOKEN,
        RSHIFT_TOKEN,
        EQ_TOKEN,        // =
        EQUAL_OP_TOKEN,  // ==
        NOT_EQUAL_OP_TOKEN,
        ADD_EQ_TOKEN,
        SUB_EQ_TOKEN,
        MUL_EQ_TOKEN,
        DIV_EQ_TOKEN,
        MOD_EQ_TOKEN,
        NEWLINE_TOKEN,
        DOT_TOKEN,
        BYTE_TOKEN,
        BOOL_TOKEN,
        END_TOKEN,
        ERROR_TOKEN,
        VAR_TOKEN,
        FOR_TOKEN,
        FOREACH_TOKEN,
        WHILE_TOKEN,
        IMPORT_TOKEN,
        DOWHILE_TOKEN,
        AS_TOKEN,
        TO_TOKEN,
        STEP_TOKEN,
        CLASS_TOKEN,
        IF_TOKEN,
        ELSE_TOKEN,
        BREAK_TOKEN,
        RETURN_TOKEN,
        CONTINUE_TOKEN,
        FUNCTION_TOKEN,
        GC_TOKEN,
        DTO_TOKEN,
        NAMESPACE_TOKEN,
        EXTENDS_TOKEN,
        YIELD_TOKEN,
        TRY_TOKEN,
        CATCH_TOKEN,
        THROW_TOKEN,
        NIL_TOKEN,
        COMPLEMENT_TOKEN,
        IS_TOKEN,
        NAMESPACE_MEMB_TOKEN
    } token_type;

    typedef struct token
    {
        char* content;
        enum token_type type;
        size_t ln;
    } token;

    token make_token(token_type type, const char* content, size_t line);

#ifdef __cplusplus
}
#endif

#endif
