#include "editor.h"
#include "row.h"

/**
 * Inserts a character at the current cursor position.
 */
void editorInsertChar(struct editorConfig *E, int c) {
  if (E->cy == E->numrows) {
    editorInsertRow(E, E->numrows, "", 0);
  }
  editorRowInsertChar(E, &E->row[E->cy], E->cx, c);
  E->cx++;
}

/**
 * Inserts a newline at the current cursor position.
 */
void editorInsertNewline(struct editorConfig *E) {
  if (E->cx == 0) {
    editorInsertRow(E, E->cy, "", 0);
  } else {
    erow *row = &E->row[E->cy];
    editorInsertRow(E, E->cy + 1, &row->chars[E->cx], row->size - E->cx);
    row = &E->row[E->cy];
    row->size = E->cx;
    row->chars[row->size] = '\0';
    editorUpdateRow(E, row);
  }
  E->cy++;
  E->cx = 0;
}

/**
 * Deletes the character to the left of the cursor.
 */
void editorDelChar(struct editorConfig *E) {
  if (E->cy == E->numrows) {
    return;
  }
  if (E->cx == 0 && E->cy == 0) {
    return;
  }
  erow *row = &E->row[E->cy];
  if (E->cx > 0) {
    editorRowDelChar(E, row, E->cx - 1);
    E->cx--;
  } else {
    E->cx = E->row[E->cy - 1].size;
    editorRowAppendString(E, &E->row[E->cy - 1], row->chars, row->size);
    editorDelRow(E, E->cy);
    E->cy--;
  }
}

/**
 * Moves the cursor in the specified direction.
 */
void editorMoveCursor(struct editorConfig *E, int key) {
  if (E->cy >= E->numrows) {
    return;
  }

  if (key == ARROW_LEFT) {
    if (E->cx != 0) {
      E->cx--;
    } else if (E->cy > 0) {
      E->cy--;
      E->cx = E->row[E->cy].size;
    }
  } else if (key == ARROW_RIGHT) {
    if (E->cy < E->numrows) {
      if (E->cx != E->row[E->cy].size) {
        E->cx++;
      } else if (E->cy + 1 < E->numrows) {
        E->cy++;
        E->cx = 0;
      }
    }
  } else if (key == ARROW_UP) {
    if (E->cy != 0) {
      E->cy--;
    }
  } else if (key == ARROW_DOWN) {
    if (E->cy < E->numrows) {
      E->cy++;
    }
  }

  if (E->cy < E->numrows) {
    int rowlen = E->row[E->cy].size;
    if (E->cx > rowlen) {
      E->cx = rowlen;
    }
  }
}
