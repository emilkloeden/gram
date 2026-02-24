#ifndef GRAM_H
#define GRAM_H

#define _DEFAULT_SOURCE
#define _BSD_SOURCE
#define _GNU_SOURCE

#include "gram_core.h"
#include "buffer.h"
#include "row.h"
#include "syntax.h"
#include "editor.h"
#include "io.h"
#include "find.h"
#include "ui.h"
#include "terminal.h"

#define CTRL_KEY(k) ((k) & 0x1f)

/**
 * Initializes the editor with default values.
 */
void initEditor(struct editorConfig *E);

/**
 * Gets the terminal window size.
 */
int getWindowSize(int *rows, int *cols);

#endif
