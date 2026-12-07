const char* tokentype_to_content[] = {
    "identifier",  "string",    "number",  "float",    ",",        ":",
    "{",           "}",         "(",       ")",        "[",        "]",
    "+",           "-",         "/",       "*",        "%",        "and",
    "<",           ">",         "<=",      ">=",       "or",       "not",
    "|",           "&",         "^",       "<<",       ">>",       "=",
    "==",          "!=",        "+=",      "-=",       "*=",       "/=",
    "%=",          "newline",   ".",       "byte",     "boolean",  "eof",
    "ERROR_TOKEN", "var",       "for",     "foreach",  "while",    "import",
    "dowhile",     "as",        "to",      "step",     "class",    "if",
    "else",        "break",     "return",  "continue", "function", "gc",
    "dto",         "namespace", "extends", "yield",    "try",      "catch",
    "throw",       "nil",       "~",
};
