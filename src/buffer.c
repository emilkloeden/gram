#include <stdlib.h>
#include <string.h>

#include "buffer.h"

/**
 * Appends len bytes from s to the dynamic buffer ab, reallocating as needed.
 * Does nothing if the realloc fails.
 */
void abAppend(struct abuf *ab, const char *s, int len) {
  char *new = realloc(ab->b, ab->len + len);

  if (new == NULL) {
    return;
  }
  /* Copy new data to end of buffer */
  memcpy(&new[ab->len], s, len);
  ab->b = new;
  ab->len += len;
}

/**
 * Frees the heap memory owned by the append buffer ab.
 */
/**
 * Frees the heap memory owned by the append buffer ab.
 */
void abFree(struct abuf *ab) { free(ab->b); }
