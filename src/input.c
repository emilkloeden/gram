#include <ctype.h>
#include <stdlib.h>
#include <unistd.h>

#include "ui.h"
#include "editor.h"
#include "io.h"
#include "find.h"
#include "terminal.h"

/**
 * Prompts for user input with a callback for each keypress.
 */
char *editorPrompt(struct editorConfig *E, char *prompt, void (*callback)(struct editorConfig *, char *, int)) {
  size_t bufsize = 128;
  char *buf = malloc(bufsize);

  size_t buflen = 0;
  buf[0] = '\0';

  while (1) {
    editorSetStatusMessage(E, prompt, buf);
    editorRefreshScreen(E);

    int c = editorReadKey();
    if (c == DEL_KEY || c == CTRL_KEY('h') || c == BACKSPACE) {
      if (buflen != 0) {
        buf[--buflen] = '\0';
      }
    } else if (c == '\x1b') {
      editorSetStatusMessage(E, "");
      if (callback) {
        callback(E, buf, c);
      }
      free(buf);
      return NULL;
    } else if (c == '\r') {
      if (buflen != 0) {
        editorSetStatusMessage(E, "");
        if (callback) {
          callback(E, buf, c);
        }
        return buf;
      }
    } else if (!iscntrl(c) && c < 128) {
      if (buflen == bufsize - 1) {
        bufsize *= 2;
        buf = realloc(buf, bufsize);
      }
      buf[buflen++] = c;
      buf[buflen] = '\0';
    }
    if (callback) {
      callback(E, buf, c);
    }
  }
}

/**
 * Processes a single keypress.
 */
void editorProcessKeypress(struct editorConfig *E) {
  static int quit_times = GRAM_QUIT_TIMES;
  int c = editorReadKey();

  switch (c) {
  case '\r':
    editorInsertNewline(E);
    break;
  case CTRL_KEY('q'):
    if (E->dirty && quit_times > 0) {
      editorSetStatusMessage(E, "WARNING!!! File has unsaved changes. "
                             "Press Cltr-Q %d more times to quit.",
                             quit_times);
      quit_times--;
      return;
    }
    write(STDOUT_FILENO, "\x1b[2J", 4);
    write(STDOUT_FILENO, "\x1b[H", 3);
    exit(0);
    break;
  case CTRL_KEY('s'):
    editorSave(E);
    break;
  case HOME_KEY:
    E->cx = 0;
    break;
  case END_KEY:
    if (E->cy < E->numrows) {
      E->cx = E->row[E->cy].size;
    }
    break;
  case CTRL_KEY('f'):
    editorFind(E);
    break;
  case BACKSPACE:
  case CTRL_KEY('h'):
  case DEL_KEY:
    if (c == DEL_KEY) {
      editorMoveCursor(E, ARROW_RIGHT);
    }
    editorDelChar(E);
    break;
  case PAGE_UP:
  case PAGE_DOWN: {
    if (c == PAGE_UP) {
      E->cy = E->rowoff;
    } else if (c == PAGE_DOWN) {
      E->cy = E->rowoff + E->screenrows - 1;
      if (E->cy > E->numrows) {
        E->cy = E->numrows;
      }
    }
    int times = E->screenrows;
    while (times--) {
      editorMoveCursor(E, c == PAGE_UP ? ARROW_UP : ARROW_DOWN);
    }
  } break;
  case ARROW_UP:
  case ARROW_DOWN:
  case ARROW_LEFT:
  case ARROW_RIGHT:
    editorMoveCursor(E, c);
    break;
  case CTRL_KEY('l'):
  case '\x1b':
    break;
  default:
    editorInsertChar(E, c);
    break;
  }
  quit_times = GRAM_QUIT_TIMES;
}
