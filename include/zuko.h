#ifndef ZUKO_H_
#define ZUKO_H_
// This header should only be included by the zuko interpreter

#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(__linux__) || defined(__APPLE__)
#include <dlfcn.h>
#include <unistd.h>
// For REPl
#include <readline/history.h>
#include <readline/readline.h>
#else
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif
#include "apiver.h"
#include "builtinfunc.h"
#include "compiler.h"
#include "convo.h"
#include "coroutineobj.h"
#include "dis.h"
#include "funobject.h"
#include "klass.h"
#include "klassobject.h"
#include "lexer.h"
#include "misc.h"
#include "module.h"
#include "nativefun.h"
#include "opcode.h"
#include "overflow.h"
#include "parser.h"
#include "repl.h"
#include "strmap.h"
#include "token.h"
#include "vm.h"
#include "zbytearray.h"
#include "zdict.h"
#include "zfileobj.h"
#include "zlist.h"
#include "zobject.h"
#include "zstr.h"
#include "zuko-src.h"

#endif
