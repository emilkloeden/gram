#ifndef GRAM_IO_H
#define GRAM_IO_H

#include "gram_core.h"

/**
 * Serializes all rows into a single string, returns allocated buffer.
 * Caller must free the returned string.
 */
char *editorRowsToString(struct editorConfig *E, int *buflen);

/**
 * Opens a file and loads its contents into the editor.
 */
void editorOpen(struct editorConfig *E, char *filename);

/**
 * Saves the current buffer to disk.
 */
void editorSave(struct editorConfig *E);

#endif
