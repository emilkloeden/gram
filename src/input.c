#include "gram.h"

/**
 * Displays prompt in the status bar (with %s replaced by the current input)
 * and collects a line of text from the user. Redraws the screen after each
 * keypress. Supports Backspace/Delete to erase the last character and ESC to
 * cancel (returns NULL). Pressing Enter with a non-empty buffer confirms the
 * input and returns the accumulated string (heap-allocated; caller must free).
 *
 * If callback is non-NULL it is called after every keypress with the current
 * buffer and the key that was pressed, enabling features like incremental
 * search to react to each character.
 */
char *editorPrompt(char *prompt, void (*callback)(char *, int)) {
  size_t bufsize = 128;
  char *buf = malloc(bufsize);

  size_t buflen = 0;
  buf[0] = '\0';

  while (1) {
    editorSetStatusMessage(prompt, buf);
    editorRefreshScreen();

    int c = editorReadKey();
    /* Backspace or Ctrl-H: delete last character */
    if (c == DEL_KEY || c == CTRL_KEY('h') || c == BACKSPACE) {
      if (buflen != 0) {
        buf[--buflen] = '\0';
      }
    } else if (c == '\x1b') {
      /* ESC: cancel input */
      editorSetStatusMessage("");
      if (callback) {
        callback(buf, c);
      }
      free(buf);
      return NULL;
    } else if (c == '\r') {
      /* Enter: confirm input if non-empty */
      if (buflen != 0) {
        editorSetStatusMessage("");
        if (callback) {
          callback(buf, c);
        }
        return buf;
      }
    } else if (!iscntrl(c) && c < 128) {
      /* Regular character: add to buffer */
      if (buflen == bufsize - 1) {
        bufsize *= 2;
        buf = realloc(buf, bufsize);
      }
      buf[buflen++] = c;
      buf[buflen] = '\0';
    }
    /* Call callback for each keypress (for incremental search, etc.) */
    if (callback) {
      callback(buf, c);
    }
  }
}

/**
 * Reads one keypress via editorReadKey() and dispatches it to the appropriate
 * editor action. Handles: Enter (insert newline), Ctrl-Q (quit, requiring
 * GRAM_QUIT_TIMES presses when there are unsaved changes), Ctrl-S (save),
 * Ctrl-F (find), Home/End (line start/end), Page Up/Down (scroll by screen),
 * arrow keys (cursor movement), Backspace/Delete (delete character), and
 * Ctrl-L/ESC (ignored). Any other printable character is inserted into the
 * buffer. Resets the quit-confirmation counter after each non-quit keypress.
 */
void editorProcessKeypress() {
  static int quit_times = GRAM_QUIT_TIMES;
  int c = editorReadKey();

  switch (c) {
  case '\r':  /* Enter */
    editorInsertNewline();
    break;
  case CTRL_KEY('q'):  /* Ctrl-Q: quit */
    if (E.dirty && quit_times > 0) {
      editorSetStatusMessage("WARNING!!! File has unsaved changes. "
                             "Press Cltr-Q %d more times to quit.",
                             quit_times);
      quit_times--;
      return;
    }
    /* Clear screen and exit */
    write(STDOUT_FILENO, "\x1b[2J", 4);
    write(STDOUT_FILENO, "\x1b[H", 3);
    exit(0);
    break;
  case CTRL_KEY('s'):  /* Ctrl-S: save */
    editorSave();
    break;
  case HOME_KEY:  /* Home: go to line start */
    E.cx = 0;
    break;
  case END_KEY:  /* End: go to line end */
    if (E.cy < E.numrows) {
      E.cx = E.row[E.cy].size;
    }
    break;
  case CTRL_KEY('f'):  /* Ctrl-F: find */
    editorFind();
    break;
  case BACKSPACE:  /* Backspace */
  case CTRL_KEY('h'):  /* Ctrl-H: backspace */
  case DEL_KEY:        /* Delete key */
    /* Delete key acts as forward delete (move right then backspace) */
    if (c == DEL_KEY) {
      editorMoveCursor(ARROW_RIGHT);
    }
    editorDelChar();
    break;
  case PAGE_UP:  /* Page Up: scroll up one screen */
  case PAGE_DOWN: {  /* Page Down: scroll down one screen */
    if (c == PAGE_UP) {
      E.cy = E.rowoff;
    } else if (c == PAGE_DOWN) {
      E.cy = E.rowoff + E.screenrows - 1;
      if (E.cy > E.numrows) {
        E.cy = E.numrows;
      }
    }
    /* Move cursor by screen height in the chosen direction */
    int times = E.screenrows;
    while (times--) {
      editorMoveCursor(c == PAGE_UP ? ARROW_UP : ARROW_DOWN);
    }
  } break;
  case ARROW_UP:    /* Arrow keys: move cursor */
  case ARROW_DOWN:
  case ARROW_LEFT:
  case ARROW_RIGHT:
    editorMoveCursor(c);
    break;
  case CTRL_KEY('l'):  /* Ctrl-L: no-op (historically refresh) */
  case '\x1b':         /* ESC: no-op */
    break;
  default:  /* Any other character: insert it */
    editorInsertChar(c);
    break;
  }
  /* Reset quit counter after any keypress */
  quit_times = GRAM_QUIT_TIMES;
}
