#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include "io.h"
#include "row.h"
#include "syntax.h"
#include "ui.h"
#include "terminal.h"

/**
 * Serializes all rows into a single string. Caller must free.
 */
char *editorRowsToString(struct editorConfig *E, int *buflen) {
  int totlen = 0;
  int j;
  for (j = 0; j < E->numrows; j++) {
    totlen += E->row[j].size + 1;
  }
  *buflen = totlen;

  char *buf = malloc(totlen);
  char *p = buf;

  for (j = 0; j < E->numrows; j++) {
    memcpy(p, E->row[j].chars, E->row[j].size);
    p += E->row[j].size;
    *p = '\n';
    p++;
  }

  return buf;
}

/**
 * Opens a file and loads its contents into the editor.
 */
void editorOpen(struct editorConfig *E, char *filename) {
  free(E->filename);
  E->filename = strdup(filename);

  editorSelectSyntaxHighlight(E);

  FILE *fp = fopen(filename, "r");
  if (!fp) {
    die("fopen");
  }

  char *line = NULL;
  size_t linecap = 0;
  ssize_t linelen;
  while ((linelen = getline(&line, &linecap, fp)) != -1) {
    while (linelen > 0 &&
           (line[linelen - 1] == '\n' || line[linelen - 1] == '\r')) {
      linelen--;
    }
    editorInsertRow(E, E->numrows, line, linelen);
  }
  free(line);
  fclose(fp);
  E->dirty = 0;
}

/**
 * Saves the current buffer to disk.
 */
void editorSave(struct editorConfig *E) {
  if (E->filename == NULL) {
    E->filename = editorPrompt(E, "Save as: %s (ESC to cancel)", NULL);
    if (E->filename == NULL) {
      editorSetStatusMessage(E, "Save aborted");
      return;
    }
    editorSelectSyntaxHighlight(E);
  }

  int len;
  char *buf = editorRowsToString(E, &len);

  int fd = open(E->filename, O_RDWR | O_CREAT, 0644);
  if (fd != -1) {
    if (ftruncate(fd, len) != -1) {
      if (write(fd, buf, len) == len) {
        close(fd);
        free(buf);
        E->dirty = 0;
        editorSetStatusMessage(E, "%d bytes written to disk", len);
        return;
      }
    }
    close(fd);
  }
  free(buf);
  editorSetStatusMessage(E, "Can't save! I/O error: %s", strerror(errno));
}
