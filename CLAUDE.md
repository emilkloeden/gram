# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build

```sh
make        # builds the gram binary from src/
make test   # run unit tests
```

Compiler flags: `-Wall -Wextra -pedantic -std=c99`

Run the editor: `./gram [filename]`

## Architecture

This is a multi-file C terminal text editor based on the "Build Your Own Text Editor" tutorial. All state lives in a single global `struct editorConfig E`.

### File Structure

```
src/
├── gram.h       # Main header with all declarations
├── gram.c       # Main entry point, global E, init
├── terminal.c   # Raw mode, key reading
├── syntax.c     # Syntax highlighting
├── filetype.c   # HLDB, keyword definitions
├── row.c        # Row operations
├── editor.c     # High-level editor ops
├── io.c         # File open/save
├── find.c       # Incremental search
├── buffer.c     # Append buffer
├── screen.c     # Rendering
└── input.c      # Input handling
```

### Key data structures

- **`editorConfig E`** (global) — all editor state: cursor position (`cx`/`cy`), render cursor (`rx`), scroll offsets (`rowoff`/`coloff`), screen dimensions, row array, dirty flag, filename, status message, and active syntax definition.
- **`erow`** — one line of text. Holds raw `chars`/`size` (what's stored) and `render`/`rsize` (what's displayed, with tabs expanded). Also holds `hl[]` (per-character highlight type) and `hl_open_comment` (multiline comment state for the next row).
- **`editorSyntax`** / **`HLDB[]`** — highlight database. Each entry defines filematch patterns, keyword lists, comment delimiters, and flags. Currently only C/C++ is defined.
- **`struct abuf`** — a simple growable byte buffer used to batch all screen writes into a single `write()` call per frame to avoid flicker.

### Two cursor coordinates

`cx`/`cy` are logical character positions in `row->chars`. `rx` is the rendered column position accounting for tab expansion (`GRAM_TAB_STOP = 8`). `editorRowCxToRx` and `editorRowRxToCx` convert between them.

### Key bindings (from `editorProcessKeypress`)

| Key | Action |
|-----|--------|
| `Ctrl-Q` | Quit (requires 3 presses if unsaved) |
| `Ctrl-S` | Save |
| `Ctrl-F` | Find (incremental search) |
| Arrow keys | Move cursor |
| `Page Up/Down` | Scroll by screen height |
| `Home`/`End` | Jump to line start/end |
