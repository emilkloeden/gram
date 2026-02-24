#include "gram.h"

/**
 * Inserts character c at the current cursor position (E.cx, E.cy). If the
 * cursor is on the phantom row beyond the last line, a new empty row is
 * created first. Advances E.cx after the insertion.
 */
void editorInsertChar(int c) {
  /* Create new row if cursor is past the last line */
  if (E.cy == E.numrows) {
    editorInsertRow(E.numrows, "", 0);
  }
  editorRowInsertChar(&E.row[E.cy], E.cx, c);
  E.cx++;
}

/**
 * Inserts a newline at the current cursor position. If the cursor is at the
 * start of a line, a new empty row is inserted above it. Otherwise, the
 * current row is split at E.cx: the text from the cursor onwards becomes a
 * new row and the current row is truncated. Moves the cursor to column 0 of
 * the new row.
 */
void editorInsertNewline() {
  if (E.cx == 0) {
    /* At start of line - insert empty row above */
    editorInsertRow(E.cy, "", 0);
  } else {
    /* Split line at cursor position */
    erow *row = &E.row[E.cy];
    /* Insert remaining text as new row below */
    editorInsertRow(E.cy + 1, &row->chars[E.cx], row->size - E.cx);
    /* Truncate current row */
    row = &E.row[E.cy];
    row->size = E.cx;
    row->chars[row->size] = '\0';
    editorUpdateRow(row);
  }
  E.cy++;
  E.cx = 0;
}

/**
 * Deletes the character to the left of the cursor (i.e., a backspace). If
 * the cursor is at column 0 of a non-first row, the current row is merged
 * into the previous one by appending its contents and deleting it, and E.cx
 * is set to the previous row's original length. Does nothing if the cursor
 * is at the very beginning of the file.
 */
void editorDelChar() {
  /* Can't delete past beginning of file */
  if (E.cy == E.numrows) {
    return;
  }
  if (E.cx == 0 && E.cy == 0) {
    return;
  }
  erow *row = &E.row[E.cy];
  if (E.cx > 0) {
    /* Delete character within current row */
    editorRowDelChar(row, E.cx - 1);
    E.cx--;
  } else {
    /* At start of row - merge with previous row */
    E.cx = E.row[E.cy - 1].size;
    editorRowAppendString(&E.row[E.cy - 1], row->chars, row->size);
    editorDelRow(E.cy);
    E.cy--;
  }
}

/**
 * Moves the cursor one step in the direction indicated by key (one of
 * ARROW_LEFT, ARROW_RIGHT, ARROW_UP, ARROW_DOWN). Horizontal movement at a
 * line boundary wraps to the end of the previous line or the start of the
 * next. After moving vertically, E.cx is clamped to the new row's length to
 * prevent the cursor from sitting past the end of a shorter line.
 */
void editorMoveCursor(int key) {
  if (E.cy >= E.numrows) {
    return;
  }

  if (key == ARROW_LEFT) {
    if (E.cx != 0) {
      E.cx--;
    } else if (E.cy > 0) {
      /* Wrap to end of previous line */
      E.cy--;
      E.cx = E.row[E.cy].size;
    }
  } else if (key == ARROW_RIGHT) {
    if (E.cy < E.numrows) {
      if (E.cx != E.row[E.cy].size) {
        E.cx++;
      } else if (E.cy + 1 < E.numrows) {
        /* Wrap to start of next line */
        E.cy++;
        E.cx = 0;
      }
    }
  } else if (key == ARROW_UP) {
    if (E.cy != 0) {
      E.cy--;
    }
  } else if (key == ARROW_DOWN) {
    if (E.cy < E.numrows) {
      E.cy++;
    }
  }

  /* Clamp cursor to end of row if we moved past it */
  if (E.cy < E.numrows) {
    int rowlen = E.row[E.cy].size;
    if (E.cx > rowlen) {
      E.cx = rowlen;
    }
  }
}
