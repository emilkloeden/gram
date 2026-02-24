#include "gram.h"

/**
 * Adjusts E.rowoff and E.coloff so that the cursor (E.cy, E.rx) is within
 * the visible screen region. Also updates E.rx from E.cx using
 * editorRowCxToRx() to account for tab-width differences between the logical
 * and rendered cursor columns. Called at the start of every screen refresh.
 */
void editorScroll() {
  E.rx = E.cx;
  if (E.cy < E.numrows) {
    E.rx = editorRowCxToRx(&E.row[E.cy], E.cx);
  }

  /* Scroll vertically if cursor is above/below viewport */
  if (E.cy < E.rowoff) {
    E.rowoff = E.cy;
  }
  if (E.cy >= E.rowoff + E.screenrows) {
    E.rowoff = E.cy - E.screenrows + 1;
  }
  /* Scroll horizontally if cursor is left/right of viewport */
  if (E.rx < E.coloff) {
    E.coloff = E.rx;
  }
  if (E.rx >= E.coloff + E.screencols) {
    E.coloff = E.rx - E.screencols + 1;
  }
}

/**
 * Renders the file content area into ab. For each screen row, either draws
 * the corresponding file row (applying ANSI color codes per the hl[] array,
 * with control characters shown as highlighted symbols) or draws a '~' gutter
 * line. Displays the welcome message on the middle gutter line when the buffer
 * is empty. Each line is cleared to the right with ESC [ K before the newline.
 */
void editorDrawRows(struct abuf *ab) {
  int y;
  for (y = 0; y < E.screenrows; y++) {
    int filerow = y + E.rowoff;
    if (filerow >= E.numrows) {
      /* Draw gutter line (empty rows or welcome message) */
      if (E.numrows == 0 && y == E.screenrows / 3) {
        char welcome[80];
        int welcomelen = snprintf(welcome, sizeof(welcome),
                                  "Gram editor -- version %s", GRAM_VERSION);
        if (welcomelen > E.screencols) {
          welcomelen = E.screencols;
        }
        /* Center the welcome message */
        int padding = (E.screencols - welcomelen) / 2;
        if (padding) {
          abAppend(ab, "~", 1);
          padding--;
        }
        while (padding--) {
          abAppend(ab, " ", 1);
        }
        abAppend(ab, welcome, welcomelen);
      } else {
        abAppend(ab, "~", 1);
      }
    } else {
      /* Draw actual file content */
      int len = E.row[filerow].rsize - E.coloff;
      if (len < 0) {
        len = 0;
      }
      if (len > E.screencols) {
        len = E.screencols;
      }
      char *c = &E.row[filerow].render[E.coloff];
      unsigned char *hl = &E.row[filerow].hl[E.coloff];
      int current_color = -1;
      int j;
      for (j = 0; j < len; j++) {
        /* Control characters: display as caret notation (e.g., ^A for \x01) */
        if (iscntrl(c[j])) {
          char sym = (c[j] <= 26) ? '@' + c[j] : '?';
          abAppend(ab, "\x1b[7m", 4);  /* Reverse video for control chars */
          abAppend(ab, &sym, 1);
          abAppend(ab, "\x1b[m", 3);    /* Reset to normal */
          /* Re-apply current color if set */
          if (current_color != -1) {
            char buf[16];
            int clen = snprintf(buf, sizeof(buf), "\x1b[%dm", current_color);
            abAppend(ab, buf, clen);
          }
        } else if (hl[j] == HL_NORMAL) {
          /* Normal text - reset color if previously colored */
          if (current_color != -1) {
            abAppend(ab, "\x1b[39m", 5);  /* Default foreground color */
            current_color = -1;
          }
          abAppend(ab, &c[j], 1);
        } else {
          /* Colored text - apply syntax highlighting color */
          int color = editorSyntaxToColor(hl[j]);
          if (color != current_color) {
            char buf[16];
            int clen = snprintf(buf, sizeof(buf), "\x1b[%dm", color);
            abAppend(ab, buf, clen);
            current_color = color;
          }
          abAppend(ab, &c[j], 1);
        }
        /* Reset foreground to default after each character */
        abAppend(ab, "\x1b[39m", 5);
      }
    }
    /* Clear to end of line, then newline */
    abAppend(ab, "\x1b[K", 3);
    abAppend(ab, "\r\n", 2);
  }
}

/**
 * Renders the status bar into ab using reverse-video attribute (ESC [ 7 m).
 * The left side shows the filename (truncated to 20 chars), line count, and
 * a "(modified)" indicator when E.dirty is set. The right side shows the
 * active filetype and the current line number / total lines, right-aligned
 * by padding with spaces.
 */
void editorDrawStatusBar(struct abuf *ab) {
  /* Reverse video: white text on black background */
  abAppend(ab, "\x1b[7m", 4);
  char status[80], rstatus[80];
  int len = snprintf(status, sizeof(status), "%.20s - %d lines %s",
                     E.filename ? E.filename : "[No Name]", E.numrows,
                     E.dirty ? "(modified)" : "");
  int rlen =
      snprintf(rstatus, sizeof(rstatus), "%s | %d/%d",
               E.syntax ? E.syntax->filetype : "no ft", E.cy + 1, E.numrows);
  if (len > E.screencols) {
    len = E.screencols;
  }
  abAppend(ab, status, len);
  /* Pad with spaces to right-align status bar info */
  while (len < E.screencols) {
    if (E.screencols - len == rlen) {
      abAppend(ab, rstatus, rlen);
      break;
    }
    abAppend(ab, " ", 1);
    len++;
  }
  abAppend(ab, "\x1b[m", 3);  /* Reset to normal */
  abAppend(ab, "\r\n", 2);
}

/**
 * Renders the message bar into ab. Clears the line with ESC [ K, then
 * displays E.statusmsg (truncated to screen width) if it was set within the
 * last 5 seconds. After 5 seconds the bar is left blank until the next
 * message is set.
 */
void editorDrawMessageBar(struct abuf *ab) {
  abAppend(ab, "\x1b[K", 3);  /* Clear to end of line */
  int msglen = strlen(E.statusmsg);
  if (msglen > E.screencols) {
    msglen = E.screencols;
  }
  if (msglen && time(NULL) - E.statusmsg_time < 5) {
    abAppend(ab, E.statusmsg, msglen);
  }
}

/**
 * Redraws the entire terminal screen. Calls editorScroll() to update scroll
 * offsets, then builds the full frame into a single abuf: hides the cursor,
 * moves to the top-left, draws the file rows, status bar, and message bar,
 * repositions the cursor to the current editor position, then shows it again.
 * Flushes everything with one write() to minimise flicker.
 */
void editorRefreshScreen() {
  editorScroll();

  struct abuf ab = ABUF_INIT;

  /* Hide cursor during redraw to avoid flicker */
  abAppend(&ab, "\x1b[?25l", 6);

  /* Move cursor to home position (top-left) */
  abAppend(&ab, "\x1b[H", 3);

  /* Draw all UI components */
  editorDrawRows(&ab);
  editorDrawStatusBar(&ab);
  editorDrawMessageBar(&ab);

  /* Position cursor at current editor position */
  char buf[32];
  snprintf(buf, sizeof(buf), "\x1b[%d;%dH", (E.cy - E.rowoff) + 1,
           (E.rx - E.coloff) + 1);
  abAppend(&ab, buf, strlen(buf));

  /* Show cursor again */
  abAppend(&ab, "\x1b[?25h", 6);

  /* Flush entire screen to terminal in one write */
  write(STDOUT_FILENO, ab.b, ab.len);

  /* Free the buffer */
  abFree(&ab);
}

/**
 * Sets E.statusmsg to a printf-formatted string and records the current time
 * in E.statusmsg_time. The message is displayed in the message bar for up to
 * 5 seconds before disappearing.
 */
void editorSetStatusMessage(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(E.statusmsg, sizeof(E.statusmsg), fmt, ap);
  va_end(ap);
  E.statusmsg_time = time(NULL);
}
