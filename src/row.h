#ifndef GRAM_ROW_H
#define GRAM_ROW_H

#include "gram_core.h"

/**
 * Converts a logical cursor column (cx) to its rendered column (rx)
 * by accounting for tab expansion.
 */
int editorRowCxToRx(erow *row, int cx);

/**
 * Converts a rendered column (rx) back to its logical cursor column (cx).
 */
int editorRowRxToCx(erow *row, int rx);

/**
 * Rebuilds row->render from row->chars by expanding tabs to spaces.
 * Calls editorUpdateSyntax to refresh highlighting.
 */
void editorUpdateRow(struct editorConfig *E, erow *row);

/**
 * Inserts a new row at position at in the editor buffer.
 */
void editorInsertRow(struct editorConfig *E, int at, char *s, size_t len);

/**
 * Frees the memory owned by a single erow.
 */
void editorFreeRow(erow *row);

/**
 * Removes the row at position at from the editor buffer.
 */
void editorDelRow(struct editorConfig *E, int at);

/**
 * Inserts a character into a row at position at.
 */
void editorRowInsertChar(struct editorConfig *E, erow *row, int at, int c);

/**
 * Appends a string to the end of a row.
 */
void editorRowAppendString(struct editorConfig *E, erow *row, char *s, size_t len);

/**
 * Deletes a character from a row at position at.
 */
void editorRowDelChar(struct editorConfig *E, erow *row, int at);

#endif
