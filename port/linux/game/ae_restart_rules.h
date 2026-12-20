/*
AE_RESTART_RULES.H

The command line a restarted game starts with on Windows (port/linux/src/ae_restart.c): the program's own path, quoted, then the
arguments the running game was given (its command line without its first word), so a game started with options starts again with them.
Pure, wide characters (the Windows API's).
*/

#ifndef AE_RESTART_RULES_H
#define AE_RESTART_RULES_H

#include <wchar.h>

/* the arguments of a command line: what follows its first word (a quoted word to its closing quote, else up to a space or tab),
leading spaces dropped; the start of the empty rest when there are none */
wchar_t const *ae_restart_arguments(wchar_t const *command_line);

/* "<exe>" <arguments> into out (size characters with the end); the path is always quoted. 1 when it fits, else 0 and out is empty */
int ae_restart_command_line(wchar_t const *exe, wchar_t const *current_command_line, wchar_t *out, int size);

#endif
