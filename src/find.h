#ifndef GRAM_FIND_H
#define GRAM_FIND_H

#include "gram_core.h"

/**
 * Callback for incremental search. Called on each keypress during search.
 */
void editorFindCallback(struct editorConfig *E, char *query, int key);

/**
 * Enters interactive search mode.
 */
void editorFind(struct editorConfig *E);

#endif
