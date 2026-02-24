#include "gram.h"

/**
 * Prints a descriptive error message via perror() and exits with status 1.
 * Before exiting, clears the screen so the error is visible on a clean
 * terminal rather than on top of leftover editor output.
 */
void die(const char *s) {
  /* ESC [ J clears the screen from cursor to end of screen */
  write(STDOUT_FILENO, "\x1b[2J", 4);
  /* ESC [ H moves cursor to home position (top-left) */
  write(STDOUT_FILENO, "\x1b[H", 3);

  perror(s);
  exit(1);
}

/**
 * Restores the terminal attributes saved before raw mode was enabled.
 * Registered with atexit() so it runs automatically on normal exit,
 * ensuring the terminal is left in a usable state.
 */
void disableRawMode() {
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &E.orig_termios) == -1) {
    die("tcsetattr");
  }
}

/**
 * Switches the terminal into raw mode so keypresses are delivered to the
 * program immediately, without line buffering or special-character processing.
 * Disables echo, canonical mode, signals (Ctrl-C/Z), and output processing.
 * Sets a read timeout of 100 ms (VTIME=1) with a minimum read size of 0.
 * The original terminal attributes are saved in E.orig_termios and restored
 * automatically via disableRawMode() registered with atexit().
 */
void enableRawMode() {
  if (tcgetattr(STDIN_FILENO, &E.orig_termios) == -1) {
    die("tcgetattr");
  }
  atexit(disableRawMode);

  struct termios raw = E.orig_termios;

  /* Disable input processing: BRKINT (break generates SIGINT), ICRNL (CR->NL),
     INPCK (parity check), ISTRIP (strip 8th bit), IXON (Ctrl-S/Q flow ctrl) */
  raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);

  /* Disable output processing: OPOST (output post-processing) */
  raw.c_oflag &= ~(OPOST);

  /* Set character size to 8 bits (CS8) */
  raw.c_cflag |= (CS8);

  /* Disable local modes: ECHO (echo input), ICANON (canonical/line buffering),
     IEXTEN (extended input processing), ISIG (Ctrl-C/Z signals) */
  raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);

  /* VMIN=0, VTIME=1: read() returns as soon as at least 1 byte is available,
     or after 100ms timeout */
  raw.c_cc[VMIN] = 0;
  raw.c_cc[VTIME] = 1;

  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) {
    die("tcsetattr");
  }
}

/**
 * Reads a single keypress from stdin and returns it as an int.
 * Blocks until a byte is available. If the byte begins an ANSI escape
 * sequence (ESC '[' ...), reads the remaining bytes and translates the
 * sequence into the appropriate editorKey enum value (arrow keys, Page
 * Up/Down, Home, End, Delete). Unrecognised escape sequences return ESC.
 */
int editorReadKey() {
  int nread;
  char c;
  while ((nread = read(STDIN_FILENO, &c, 1)) != 1) {
    if (nread == -1 && errno != EAGAIN) {
      die("read");
    }
  }

  /* ESC character - could be start of escape sequence */
  if (c == '\x1b') {
    char seq[3];

    /* Read up to 2 more characters to form escape sequence */
    if (read(STDIN_FILENO, &seq[0], 1) != 1) {
      return '\x1b';  /* ESC pressed alone */
    }
    if (read(STDIN_FILENO, &seq[1], 1) != 1) {
      return '\x1b';  /* Incomplete sequence */
    }

    /* ESC [ ... - CSI (Control Sequence Introducer) */
    if (seq[0] == '[') {
      /* Extended escape: ESC [ 0-9 ~ (e.g., Home=1~, End=4~, Del=3~) */
      if (seq[1] >= '0' && seq[1] <= '9') {
        if (read(STDIN_FILENO, &seq[2], 1) != 1) {
          return '\x1b';
        }
        if (seq[2] == '~') {
          switch (seq[1]) {
          case '1': return HOME_KEY;
          case '3': return DEL_KEY;
          case '4': return END_KEY;
          case '5': return PAGE_UP;
          case '6': return PAGE_DOWN;
          case '7': return HOME_KEY;
          case '8': return END_KEY;
          }
        }
      } else {
        /* Simple CSI: ESC [ A/B/C/D (arrows) or H/F (Home/End) */
        switch (seq[1]) {
        case 'A': return ARROW_UP;
        case 'B': return ARROW_DOWN;
        case 'C': return ARROW_RIGHT;
        case 'D': return ARROW_LEFT;
        case 'H': return HOME_KEY;
        case 'F': return END_KEY;
        }
      }
    } else if (seq[0] == 'O') {
      /* SS3 (Single Shift 3): ESC O H/F (alternative Home/End) */
      switch (seq[1]) {
      case 'H': return HOME_KEY;
      case 'F': return END_KEY;
      }
    }
    return '\x1b';  /* Unrecognized escape sequence */
  } else {
    return c;  /* Regular character */
  }
}

/**
 * Queries the terminal for the current cursor position using the CPR escape
 * sequence (ESC [ 6 n) and parses the response (ESC [ row ; col R) into
 * *rows and *cols. Returns 0 on success, -1 on failure.
 * Used as a fallback when ioctl(TIOCGWINSZ) is unavailable.
 */
int getCursorPosition(int *rows, int *cols) {
  char buf[32];
  unsigned int i = 0;

  /* Send Device Status Report: cursor position query */
  if (write(STDOUT_FILENO, "\x1b[6n", 4) != 4) {
    return -1;
  }

  /* Read response: ESC [ row ; col R */
  while (i < sizeof(buf) - 1) {
    if (read(STDIN_FILENO, &buf[i], 1) != 1) {
      break;
    }
    if (buf[i] == 'R') {  /* End of response */
      break;
    }
    i++;
  }
  buf[i] = '\0';

  /* Validate response format */
  if (buf[0] != '\x1b' || buf[1] != '[') {
    return -1;
  }
  if (sscanf(&buf[2], "%d;%d", rows, cols) != 2) {
    return -1;
  }
  return 0;
}

/**
 * Obtains the terminal window size in rows and columns and stores them in
 * *rows and *cols. Tries ioctl(TIOCGWINSZ) first; if that fails or returns
 * zero columns, falls back to moving the cursor to the bottom-right corner
 * and calling getCursorPosition() to infer the dimensions.
 * Returns 0 on success, -1 on failure.
 */
int getWindowSize(int *rows, int *cols) {
  struct winsize ws;

  /* Try ioctl first - most reliable method */
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0) {
    /* Fallback: move cursor to bottom-right and query position.
       ESC [ 999C moves right 999 times, ESC [ 999B moves down 999 times */
    if (write(STDOUT_FILENO, "\x1b[999C\x1b[999B", 12) != 12) {
      return -1;
    }
    return getCursorPosition(rows, cols);
  } else {
    *cols = ws.ws_col;
    *rows = ws.ws_row;
    return 0;
  }
}
