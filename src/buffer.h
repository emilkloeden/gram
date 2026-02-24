#ifndef GRAM_BUFFER_H
#define GRAM_BUFFER_H

#include "gram_core.h"

/**
 * Appends len bytes from s to the dynamic buffer ab, reallocating as needed.
 */
void abAppend(struct abuf *ab, const char *s, int len);

/**
 * Frees the heap memory owned by the append buffer ab.
 */
void abFree(struct abuf *ab);

#endif
