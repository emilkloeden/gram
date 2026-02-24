#include "gram.h"

/* Global editor state - single instance */
struct editorConfig E;

/**
 * Initializes all fields of the global editor state E to their default values
 * (zero cursor, no rows, no filename, no syntax, clean dirty flag). Queries
 * the terminal dimensions with getWindowSize() and reserves the bottom two
 * rows for the status bar and message bar by decrementing E.screenrows.
 */
void initEditor() {
  E.cx = 0;
  E.cy = 0;
  E.rx = 0;
  E.rowoff = 0;
  E.coloff = 0;
  E.numrows = 0;
  E.row = NULL;
  E.dirty = 0;
  E.filename = NULL;
  E.statusmsg[0] = '\0';
  E.statusmsg_time = 0;
  E.syntax = NULL;

  /* Get terminal size - abort if we can't */
  if (getWindowSize(&E.screenrows, &E.screencols) == -1) {
    die("getWindowSize");
  }
  /* Reserve bottom 2 rows for status bar and message bar */
  E.screenrows -= 2;
}

/**
 * Entry point. Enables raw terminal mode, initializes the editor, and opens
 * the file given as the first command-line argument (if any). Sets an initial
 * help message in the status bar, then enters the main event loop: refresh
 * the screen, process one keypress, repeat.
 */
int main(int argc, char *argv[]) {
  enableRawMode();
  initEditor();
  if (argc >= 2) {
    editorOpen(argv[1]);
  }

  editorSetStatusMessage("HELP: Ctrl-S = save | Ctrl-Q = quit | Ctrl-F = find");

  while (1) {
    editorRefreshScreen();
    editorProcessKeypress();
  }
  return 0;
}
