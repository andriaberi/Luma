#ifndef LUMA_TODO_H
#define LUMA_TODO_H

#include <stdio.h>
#include <stdlib.h>

// Temporary: the body of a stub. Pass the stub's parameters so -Wunused-parameter stays quiet:
// TODO(p, kind). Prints which function is missing and exits 1. Delete this file once nothing includes it.
#define TODO(...) todo_(__func__, __VA_ARGS__)

_Noreturn static inline void todo_(const char *fn, ...) {
    fprintf(stderr, "luma: %s() is not implemented yet\n", fn);
    exit(1);
}

#endif
