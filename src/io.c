#include "gram.h"

/**
 * Serializes all rows in the editor buffer into a single heap-allocated
 * string, with each row terminated by a newline character. Sets *buflen to
 * the total number of bytes in the returned buffer. The caller is responsible
 * for freeing the returned string.
 */
char *editorRowsToString(int *buflen) {
  int totlen = 0;
  int j;
  /* Calculate total length needed: each row + newline */
  for (j = 0; j < E.numrows; j++) {
    totlen += E.row[j].size + 1;
  }
  *buflen = totlen;

  char *buf = malloc(totlen);
  char *p = buf;

  for (j = 0; j < E.numrows; j++) {
    memcpy(p, E.row[j].chars, E.row[j].size);
    p += E.row[j].size;
    *p = '\n';
    p++;
  }

  return buf;
}

/**
 * Opens the file at the given path and loads its contents into the editor
 * row array, one erow per line. Strips trailing CR and LF from each line.
 * Stores a copy of the filename in E.filename, selects the appropriate
 * syntax highlighting, and resets E.dirty to 0.
 */
void editorOpen(char *filename) {
  free(E.filename);
  E.filename = strdup(filename);

  /* Select syntax highlighting based on file extension */
  editorSelectSyntaxHighlight();

  FILE *fp = fopen(filename, "r");
  if (!fp) {
    die("fopen");
  }

  /* Read file line by line */
  char *line = NULL;
  size_t linecap = 0;
  ssize_t linelen;
  while ((linelen = getline(&line, &linecap, fp)) != -1) {
    /* Strip trailing newline/carriage return */
    while (linelen > 0 &&
           (line[linelen - 1] == '\n' || line[linelen - 1] == '\r')) {
      linelen--;
    }
    editorInsertRow(E.numrows, line, linelen);
  }
  free(line);
  fclose(fp);
  E.dirty = 0;
}

/**
 * Saves the current buffer to E.filename. If no filename is set, prompts
 * the user for one (and selects syntax highlighting for the new name).
 * Serializes the buffer with editorRowsToString(), then writes atomically
 * by opening with O_RDWR | O_CREAT, calling ftruncate() to set the file
 * size, and writing the full contents. Displays a status message reporting
 * the number of bytes written or an I/O error.
 */
void editorSave() {
  if (E.filename == NULL) {
    E.filename = editorPrompt("Save as: %s (ESC to cancel)", NULL);
    if (E.filename == NULL) {
      editorSetStatusMessage("Save aborted");
      return;
    }
    /* Re-select syntax highlighting for new filename */
    editorSelectSyntaxHighlight();
  }

  int len;
  char *buf = editorRowsToString(&len);

  /* Open file with read/write, create if doesn't exist */
  int fd = open(E.filename, O_RDWR | O_CREAT, 0644);
  if (fd != -1) {
    /* Truncate to desired length (atomic operation) */
    if (ftruncate(fd, len) != -1) {
      if (write(fd, buf, len) == len) {
        close(fd);
        free(buf);
        E.dirty = 0;
        editorSetStatusMessage("%d bytes written to disk", len);
        return;
      }
    }
    close(fd);
  }
  free(buf);
  editorSetStatusMessage("Can't save! I/O error: %s", strerror(errno));
}
