#ifndef GRAM_UI_H
#define GRAM_UI_H

#include "gram_core.h"

/**
 * Adjusts scroll offsets so cursor is within visible screen.
 */
void editorScroll(struct editorConfig *E);

/**
 * Renders the file content area.
 */
void editorDrawRows(struct editorConfig *E, struct abuf *ab);

/**
 * Renders the status bar.
 */
void editorDrawStatusBar(struct editorConfig *E, struct abuf *ab);

/**
 * Renders the message bar.
 */
void editorDrawMessageBar(struct editorConfig *E, struct abuf *ab);

/**
 * Redraws the entire screen.
 */
void editorRefreshScreen(struct editorConfig *E);

/**
 * Sets the status message to display.
 */
void editorSetStatusMessage(struct editorConfig *E, const char *fmt, ...);

/**
 * Prompts for user input with a callback for each keypress.
 */
char *editorPrompt(struct editorConfig *E, char *prompt, void (*callback)(struct editorConfig *, char *, int));

/**
 * Processes a single keypress.
 */
void editorProcessKeypress(struct editorConfig *E);

#endif
