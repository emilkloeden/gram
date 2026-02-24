#include "gram.h"

/**
 * Keystroke callback used by editorFind() during incremental search.
 * On each call, searches forward or backward (toggled by arrow keys) through
 * all rows for the current query string. Highlights matching text in the row
 * using HL_MATCH, restoring the previous row's highlight when the match moves.
 * Pressing Enter or ESC resets the search state and returns without moving.
 */
void editorFindCallback(char *query, int key) {
  static int last_match = -1;  /* Row index of last match */
  static int direction = 1;     /* 1 = forward, -1 = backward */

  /* Static variables preserve state across callback invocations */
  static int saved_hl_line;     /* Row that had its highlights saved */
  static char *saved_hl = NULL; /* Original highlights from that row */

  /* Restore saved highlights from previous match */
  if (saved_hl) {
    memcpy(E.row[saved_hl_line].hl, saved_hl, E.row[saved_hl_line].rsize);
    free(saved_hl);
    saved_hl = NULL;
  }

  /* ESC or Enter - cancel/confirm search */
  if (key == '\r' || key == '\x1b') {
    last_match = -1;
    direction = 1;
    return;
  }
  /* Arrow right/down = forward search */
  else if (key == ARROW_RIGHT || key == ARROW_DOWN) {
    direction = 1;
  }
  /* Arrow left/up = backward search */
  else if (key == ARROW_LEFT || key == ARROW_UP) {
    direction = -1;
  }
  /* New character typed - reset search */
  else {
    last_match = -1;
    direction = 1;
  }

  if (last_match == -1) {
    direction = 1;
  }

  /* Search through all rows in the chosen direction */
  int current = last_match;
  int i;
  for (i = 0; i < E.numrows; i++) {
    current += direction;
    /* Wrap around at edges */
    if (current == -1) {
      current = E.numrows - 1;
    } else if (current == E.numrows) {
      current = 0;
    }

    erow *row = &E.row[current];
    char *match = strstr(row->render, query);
    if (match) {
      /* Found a match - move cursor to it */
      last_match = current;
      E.cy = current;
      E.cx = editorRowRxToCx(row, match - row->render);
      /* Scroll to show match */
      E.rowoff = E.numrows;

      /* Save current row's highlights before applying match highlight */
      saved_hl_line = current;
      saved_hl = malloc(row->rsize);
      memcpy(saved_hl, row->hl, row->rsize);
      /* Highlight the matched text */
      memset(&row->hl[match - row->render], HL_MATCH, strlen(query));
      break;
    }
  }
}

/**
 * Enters interactive search mode. Displays a prompt via editorPrompt() with
 * editorFindCallback() as the keystroke handler so the view updates on each
 * character typed. If the user cancels with ESC, restores the cursor position
 * and scroll offsets that were saved before the search began.
 */
void editorFind() {
  /* Save current position in case user cancels */
  int saved_cx = E.cx;
  int saved_cy = E.cy;
  int saved_coloff = E.coloff;
  int saved_rowoff = E.rowoff;
  char *query =
      editorPrompt("Search: %s (ESC/Arrows/Enter)", editorFindCallback);
  if (query) {
    free(query);
  } else {
    /* User cancelled - restore position */
    E.cx = saved_cx;
    E.cy = saved_cy;
    E.coloff = saved_coloff;
    E.rowoff = saved_rowoff;
  }
}
