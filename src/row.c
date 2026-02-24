#include "gram.h"

/**
 * Converts a logical cursor column (cx, an index into row->chars) to its
 * rendered column (rx, an index into row->render) by accumulating the extra
 * width consumed by tab characters. Each tab advances rx to the next multiple
 * of GRAM_TAB_STOP. Returns the rendered column index.
 *
 * Example: with TAB_STOP=8, "ab\t" -> cx 0='a', cx 1='b', cx 2='\t' gives rx=8
 */
int editorRowCxToRx(erow *row, int cx) {
  int rx = 0;
  int j;
  for (j = 0; j < cx; j++) {
    if (row->chars[j] == '\t') {
      /* Tab expands to next tab stop: position (8, 16, 24...) minus current position */
      rx += (GRAM_TAB_STOP - 1) - (rx % GRAM_TAB_STOP);
    }
    rx++;
  }
  return rx;
}

/**
 * Converts a rendered column (rx, an index into row->render) back to its
 * logical cursor column (cx, an index into row->chars) by stepping through
 * the row's characters and accumulating the rendered width of each. Returns
 * the logical column index corresponding to the given rendered column.
 */
int editorRowRxToCx(erow *row, int rx) {
  int cur_rx = 0;
  int cx;
  for (cx = 0; cx < row->size; cx++) {
    if (row->chars[cx] == '\t') {
      cur_rx += (GRAM_TAB_STOP - 1) - (cur_rx % GRAM_TAB_STOP);
    }
    cur_rx++;
    if (cur_rx > rx) {
      return cx;
    }
  }
  return cx;
}

/**
 * Rebuilds row->render from row->chars by expanding each tab character into
 * spaces up to the next GRAM_TAB_STOP boundary. Updates row->rsize to the
 * length of the rendered string, then calls editorUpdateSyntax() to refresh
 * the highlight array for the new render content.
 */
void editorUpdateRow(erow *row) {
  /* Count tabs to calculate required buffer size */
  int tabs = 0;
  int j;
  for (j = 0; j < row->size; j++) {
    if (row->chars[j] == '\t') {
      tabs++;
    }
  }
  free(row->render);
  /* Each tab can expand to up to TAB_STOP-1 extra spaces */
  row->render = malloc(row->size + tabs * (GRAM_TAB_STOP - 1) + 1);

  int idx = 0;
  for (j = 0; j < row->size; j++) {
    if (row->chars[j] == '\t') {
      /* Expand tab to spaces up to next tab stop */
      row->render[idx++] = ' ';
      while (idx % GRAM_TAB_STOP != 0) {
        row->render[idx++] = ' ';
      }
    } else {
      row->render[idx++] = row->chars[j];
    }
  }
  row->render[idx] = '\0';
  row->rsize = idx;

  /* Update syntax highlighting for the rendered content */
  editorUpdateSyntax(row);
}

/**
 * Inserts a new row containing the string s (of length len) at position at
 * in E.row[], shifting subsequent rows down. Updates the idx field of every
 * affected row, initializes the new row's fields, and calls editorUpdateRow()
 * to populate its render buffer and syntax highlighting. Increments E.numrows
 * and E.dirty.
 */
void editorInsertRow(int at, char *s, size_t len) {
  if (at < 0 || at > E.numrows) {
    return;
  }
  /* Make room for one more row */
  E.row = realloc(E.row, sizeof(erow) * (E.numrows + 1));
  /* Shift existing rows down */
  memmove(&E.row[at + 1], &E.row[at], sizeof(erow) * (E.numrows - at));

  /* Update indices of shifted rows */
  for (int j = at + 1; j <= E.numrows; j++) {
    E.row[j].idx++;
  }
  E.row[at].idx = at;

  /* Initialize new row */
  E.row[at].size = len;
  E.row[at].chars = malloc(len + 1);
  memcpy(E.row[at].chars, s, len);
  E.row[at].chars[len] = '\0';

  E.row[at].rsize = 0;
  E.row[at].render = NULL;
  E.row[at].hl = NULL;
  E.row[at].hl_open_comment = 0;
  editorUpdateRow(&E.row[at]);

  E.numrows++;
  E.dirty++;
}

/**
 * Releases the heap memory owned by a single erow: the rendered string
 * buffer, the raw character buffer, and the highlight array. Does not free
 * the erow struct itself.
 */
void editorFreeRow(erow *row) {
  free(row->render);
  free(row->chars);
  free(row->hl);
}

/**
 * Removes the row at position at from E.row[], freeing its memory, shifting
 * subsequent rows up, and decrementing their idx fields. Decrements E.numrows
 * and increments E.dirty.
 */
void editorDelRow(int at) {
  if (at < 0 || at >= E.numrows) {
    return;
  }
  editorFreeRow(&E.row[at]);
  /* Shift rows up */
  memmove(&E.row[at], &E.row[at + 1], sizeof(erow) * (E.numrows - at - 1));
  /* Update indices */
  for (int j = at; j < E.numrows - 1; j++) {
    E.row[j].idx--;
  }
  E.numrows--;
  E.dirty++;
}

/**
 * Inserts character c into row->chars at position at, growing the buffer by
 * one byte. If at is out of range, the character is appended at the end.
 * Calls editorUpdateRow() to refresh the render buffer and syntax, and
 * increments E.dirty.
 */
void editorRowInsertChar(erow *row, int at, int c) {
  if (at < 0 || at > row->size) {
    at = row->size;
  }
  row->chars = realloc(row->chars, row->size + 2);
  /* Make space at position at */
  memmove(&row->chars[at + 1], &row->chars[at], row->size - at + 1);
  row->size++;
  row->chars[at] = c;
  editorUpdateRow(row);
  E.dirty++;
}

/**
 * Appends the string s (of length len) to the end of row->chars, growing
 * the buffer accordingly. Calls editorUpdateRow() to refresh the render
 * buffer and syntax, and increments E.dirty.
 */
void editorRowAppendString(erow *row, char *s, size_t len) {
  row->chars = realloc(row->chars, row->size + len + 1);
  memcpy(&row->chars[row->size], s, len);
  row->size += len;
  row->chars[row->size] = '\0';
  editorUpdateRow(row);
  E.dirty++;
}

/**
 * Deletes the character at position at within row->chars by shifting
 * subsequent bytes left. Calls editorUpdateRow() to refresh the render
 * buffer and syntax, and increments E.dirty. Does nothing if at is out
 * of range.
 */
void editorRowDelChar(erow *row, int at) {
  if (at < 0 || at >= row->size) {
    return;
  }
  /* Shift characters left to overwrite the deleted character */
  memmove(&row->chars[at], &row->chars[at + 1], row->size - at);
  row->size--;
  editorUpdateRow(row);
  E.dirty++;
}
