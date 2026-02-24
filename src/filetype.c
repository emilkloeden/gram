#include "gram.h"

/**
 * File extensions to match for C syntax highlighting.
 */
char *C_HL_extensions[] = {".c", ".h", ".cpp", NULL};

/**
 * C language keywords. Keywords ending with '|' are type keywords (e.g., "int|")
 * and are highlighted with a different color than control flow keywords.
 */
char *C_HL_keywords[] = {"switch",    "if",      "while",   "for",    "break",
                         "continue",  "return",  "else",    "struct", "union",
                         "typedef",   "static",  "enum",    "class",  "case",
                         "int|",      "long|",   "double|", "float|", "char|",
                         "unsigned|", "signed|", "void|",   NULL};

/**
 * Syntax highlighting database for supported file types.
 * Each entry defines: filetype name, file extensions to match, keywords,
 * comment delimiters, and highlighting flags.
 */
struct editorSyntax HLDB[] = {{"c", C_HL_extensions, C_HL_keywords, "//", "/*",
                               "*/",
                               HL_HIGHLIGHT_NUMBERS | HL_HIGHLIGHT_STRINGS}};

/**
 * Number of entries in the HLDB array.
 */
#define HLDB_ENTRIES (sizeof(HLDB) / sizeof(HLDB[0]))
