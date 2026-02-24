#include <check.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <termios.h>
#include <time.h>

#define KILO_TAB_STOP 8

enum editorHighlight {
  HL_NORMAL = 0,
  HL_COMMENT,
  HL_MLCOMMENT,
  HL_KEYWORD1,
  HL_KEYWORD2,
  HL_STRING,
  HL_NUMBER,
  HL_MATCH
};

typedef struct erow {
  int idx;
  int size;
  int rsize;
  char *chars;
  char *render;
  unsigned char *hl;
  int hl_open_comment;
} erow;

struct editorSyntax {
  char *filetype;
  char **filematch;
  char **keywords;
  char *singleline_comment_start;
  char *multiline_comment_start;
  char *multiline_comment_end;
  int flags;
};

struct editorConfig {
  int cx, cy;
  int rx;
  int rowoff;
  int coloff;
  int screenrows;
  int screencols;
  int numrows;
  erow *row;
  int dirty;
  char *filename;
  char statusmsg[80];
  time_t statusmsg_time;
  struct editorSyntax *syntax;
  struct termios orig_termios;
};

struct editorConfig E;

#define HL_HIGHLIGHT_NUMBERS (1 << 0)
#define HL_HIGHLIGHT_STRINGS (1 << 1)

#define HLDB_ENTRIES 1

struct editorSyntax HLDB[1];

/*** is_seperator ***/
int is_seperator(int c) {
  return isspace(c) || c == '\0' || strchr(",.()+-/*=~%<>[];", c) != NULL;
}

/*** editorRowCxToRx ***/
int editorRowCxToRx(erow *row, int cx) {
  int rx = 0;
  int j;
  for (j = 0; j < cx; j++) {
    if (row->chars[j] == '\t') {
      rx += (KILO_TAB_STOP - 1) - (rx % KILO_TAB_STOP);
    }
    rx++;
  }
  return rx;
}

/*** editorRowRxToCx ***/
int editorRowRxToCx(erow *row, int rx) {
  int cur_rx = 0;
  int cx;
  for (cx = 0; cx < row->size; cx++) {
    if (row->chars[cx] == '\t') {
      cur_rx += (KILO_TAB_STOP - 1) - (cur_rx % KILO_TAB_STOP);
    }
    cur_rx++;
    if (cur_rx > rx) {
      return cx;
    }
  }
  return cx;
}

/*** Test Cases ***/

START_TEST(test_is_seperator_whitespace) {
  ck_assert_int_eq(is_seperator(' '), 1);
  ck_assert_int_eq(is_seperator('\t'), 1);
  ck_assert_int_eq(is_seperator('\n'), 1);
}
END_TEST

START_TEST(test_is_seperator_punctuation) {
  ck_assert_int_eq(is_seperator(','), 1);
  ck_assert_int_eq(is_seperator('.'), 1);
  ck_assert_int_eq(is_seperator('('), 1);
  ck_assert_int_eq(is_seperator(')'), 1);
  ck_assert_int_eq(is_seperator(';'), 1);
}
END_TEST

START_TEST(test_is_seperator_non_separator) {
  ck_assert_int_eq(is_seperator('a'), 0);
  ck_assert_int_eq(is_seperator('Z'), 0);
  ck_assert_int_eq(is_seperator('0'), 0);
  ck_assert_int_eq(is_seperator('_'), 0);
}
END_TEST

START_TEST(test_editorRowCxToRx_no_tabs) {
  erow row;
  row.chars = "hello";
  row.size = 5;

  ck_assert_int_eq(editorRowCxToRx(&row, 0), 0);
  ck_assert_int_eq(editorRowCxToRx(&row, 1), 1);
  ck_assert_int_eq(editorRowCxToRx(&row, 5), 5);
}
END_TEST

START_TEST(test_editorRowCxToRx_with_tabs) {
  erow row;
  row.chars = "\t";
  row.size = 1;

  ck_assert_int_eq(editorRowCxToRx(&row, 0), 0);
  ck_assert_int_eq(editorRowCxToRx(&row, 1), 8);
}
END_TEST

START_TEST(test_editorRowCxToRx_mixed) {
  erow row;
  row.chars = "\ta";
  row.size = 2;

  ck_assert_int_eq(editorRowCxToRx(&row, 0), 0);
  ck_assert_int_eq(editorRowCxToRx(&row, 1), 8);
  ck_assert_int_eq(editorRowCxToRx(&row, 2), 9);
}
END_TEST

START_TEST(test_editorRowRxToCx_no_tabs) {
  erow row;
  row.chars = "hello";
  row.size = 5;

  ck_assert_int_eq(editorRowRxToCx(&row, 0), 0);
  ck_assert_int_eq(editorRowRxToCx(&row, 1), 1);
  ck_assert_int_eq(editorRowRxToCx(&row, 4), 4);
  ck_assert_int_eq(editorRowRxToCx(&row, 5), 5);
}
END_TEST

START_TEST(test_editorRowRxToCx_with_tabs) {
  erow row;
  row.chars = "\t";
  row.size = 1;

  ck_assert_int_eq(editorRowRxToCx(&row, 0), 0);
  ck_assert_int_eq(editorRowRxToCx(&row, 7), 0);
  ck_assert_int_eq(editorRowRxToCx(&row, 8), 1);
}
END_TEST

START_TEST(test_editorRowRxToCx_roundtrip) {
  erow row;
  row.chars = "a\tb";
  row.size = 4;

  for (int rx = 0; rx <= 10; rx++) {
    int cx = editorRowRxToCx(&row, rx);
    int rx_back = editorRowCxToRx(&row, cx);
    ck_assert_int_le(rx_back, rx);
  }
}
END_TEST

Suite *kilo_suite(void) {
  Suite *s;
  TCase *tc_core;

  s = suite_create("Kilo");
  tc_core = tcase_create("Core");

  tcase_add_test(tc_core, test_is_seperator_whitespace);
  tcase_add_test(tc_core, test_is_seperator_punctuation);
  tcase_add_test(tc_core, test_is_seperator_non_separator);

  tcase_add_test(tc_core, test_editorRowCxToRx_no_tabs);
  tcase_add_test(tc_core, test_editorRowCxToRx_with_tabs);
  tcase_add_test(tc_core, test_editorRowCxToRx_mixed);

  tcase_add_test(tc_core, test_editorRowRxToCx_no_tabs);
  tcase_add_test(tc_core, test_editorRowRxToCx_with_tabs);
  tcase_add_test(tc_core, test_editorRowRxToCx_roundtrip);

  suite_add_tcase(s, tc_core);

  return s;
}

int main(void) {
  int number_failed;
  Suite *s;
  SRunner *sr;

  s = kilo_suite();
  sr = srunner_create(s);

  srunner_set_fork_status(sr, CK_NOFORK);
  srunner_run_all(sr, CK_NORMAL);
  number_failed = srunner_ntests_failed(sr);
  srunner_free(sr);

  return (number_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
