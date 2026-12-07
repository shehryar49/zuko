#ifndef ZUKO_REPL_H_
#define ZUKO_REPL_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stdio.h>

#ifndef _WIN32
#include <readline/history.h>
#include <readline/readline.h>
#endif

    extern bool REPL_MODE;
    void repl_init();
    void repl();

#ifdef __cplusplus
}
#endif

#endif
