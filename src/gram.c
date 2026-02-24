#include "gram.h"

/* Global editor state - single instance */
struct editorConfig E;

/**
 * Initializes the editor with default values.
 */
void initEditor(struct editorConfig *E) {
  E->cx = 0;
  E->cy = 0;
  E->rx = 0;
  E->rowoff = 0;
  E->coloff = 0;
  E->numrows = 0;
  E->row = NULL;
  E->dirty = 0;
  E->filename = NULL;
  E->statusmsg[0] = '\0';
  E->statusmsg_time = 0;
  E->syntax = NULL;

  if (getWindowSize(&E->screenrows, &E->screencols) == -1) {
    die("getWindowSize");
  }
  E->screenrows -= 2;
}

/**
 * Entry point.
 */
int main(int argc, char *argv[]) {
  enableRawMode();
  initEditor(&E);
  if (argc >= 2) {
    editorOpen(&E, argv[1]);
  }

  editorSetStatusMessage(&E, "HELP: Ctrl-S = save | Ctrl-Q = quit | Ctrl-F = find");

  while (1) {
    editorRefreshScreen(&E);
    editorProcessKeypress(&E);
  }
  return 0;
}
