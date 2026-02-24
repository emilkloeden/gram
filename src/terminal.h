#ifndef GRAM_TERMINAL_H
#define GRAM_TERMINAL_H

#include <termios.h>

#define CTRL_KEY(k) ((k) & 0x1f)

/**
 * Prints an error message and exits.
 */
void die(const char *s);

/**
 * Restores the terminal to cooked mode.
 */
void disableRawMode(void);

/**
 * Sets the terminal to raw mode.
 */
void enableRawMode(void);

/**
 * Reads a keypress from the terminal.
 */
int editorReadKey(void);

/**
 * Gets the current cursor position.
 */
int getCursorPosition(int *rows, int *cols);

/**
 * Gets the terminal window size.
 */
int getWindowSize(int *rows, int *cols);

#endif
