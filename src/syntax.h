#ifndef GRAM_SYNTAX_H
#define GRAM_SYNTAX_H

#include "gram_core.h"

/**
 * Returns non-zero if c is a word separator character.
 */
int is_seperator(int c);

/**
 * Recomputes the syntax highlight array (row->hl) for a single row.
 */
void editorUpdateSyntax(struct editorConfig *E, erow *row);

/**
 * Maps an editorHighlight value to an ANSI color code.
 */
int editorSyntaxToColor(int hl);

/**
 * Selects syntax highlighting based on file extension.
 */
void editorSelectSyntaxHighlight(struct editorConfig *E);

#endif
