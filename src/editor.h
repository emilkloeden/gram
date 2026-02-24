#ifndef GRAM_EDITOR_H
#define GRAM_EDITOR_H

#include "gram_core.h"

/**
 * Inserts a character at the current cursor position.
 */
void editorInsertChar(struct editorConfig *E, int c);

/**
 * Inserts a newline at the current cursor position.
 */
void editorInsertNewline(struct editorConfig *E);

/**
 * Deletes the character to the left of the cursor.
 */
void editorDelChar(struct editorConfig *E);

/**
 * Moves the cursor in the specified direction.
 */
void editorMoveCursor(struct editorConfig *E, int key);

#endif
