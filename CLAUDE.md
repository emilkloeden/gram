# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build

```sh
make        # builds the kilo binary from kilo.c
```

Compiler flags: `-Wall -Wextra -pedantic -std=c99`

Run the editor: `./kilo [filename]`

There are no tests. Manual testing requires running the binary in a terminal.

## Architecture

This is a single-file C terminal text editor (`kilo.c`) based on the "Build Your Own Text Editor" tutorial. All state lives in a single global `struct editorConfig E`.

### Key data structures

- **`editorConfig E`** (global) — all editor state: cursor position (`cx`/`cy`), render cursor (`rx`), scroll offsets (`rowoff`/`coloff`), screen dimensions, row array, dirty flag, filename, status message, and active syntax definition.
- **`erow`** — one line of text. Holds raw `chars`/`size` (what's stored) and `render`/`rsize` (what's displayed, with tabs expanded). Also holds `hl[]` (per-character highlight type) and `hl_open_comment` (multiline comment state for the next row).
- **`editorSyntax`** / **`HLDB[]`** — highlight database. Each entry defines filematch patterns, keyword lists, comment delimiters, and flags. Currently only C/C++ is defined.
- **`struct abuf`** — a simple growable byte buffer used to batch all screen writes into a single `write()` call per frame to avoid flicker.

### Two cursor coordinates

`cx`/`cy` are logical character positions in `row->chars`. `rx` is the rendered column position accounting for tab expansion (`KILO_TAB_STOP = 8`). `editorRowCxToRx` and `editorRowRxToCx` convert between them.

### Render loop

`editorRefreshScreen()` is called each iteration of the main loop. It: scrolls (`editorScroll`), builds the full screen into an `abuf`, draws rows with ANSI color codes, draws the status bar and message bar, positions the cursor, and flushes everything with one `write()`.

### Code sections (in order)

1. **terminal** — raw mode setup (`enableRawMode`/`disableRawMode`), key reading (`editorReadKey` parses escape sequences into `editorKey` enum values).
2. **syntax highlighting** — `editorUpdateSyntax` walks `row->render` and fills `row->hl[]`. Propagates multiline comment state to the next row recursively.
3. **row operations** — insert/delete/update individual rows; `editorUpdateRow` expands tabs into spaces and calls `editorUpdateSyntax`.
4. **editor operations** — high-level insert/delete char and newline (operate on rows via row operations).
5. **file i/o** — `editorOpen` reads a file into rows; `editorSave` writes rows back using `ftruncate` + `write`.
6. **find** — incremental search via `editorPrompt` with a callback that highlights matches.
7. **append buffer** — `abuf`/`abAppend`/`abFree`.
8. **output** — `editorRefreshScreen`, `editorDrawRows`, `editorDrawStatusBar`, `editorDrawMessageBar`.
9. **input** — `editorPrompt` (generic interactive input with optional keystroke callback), `editorMoveCursor`, `editorProcessKeypress` (main key dispatch).
10. **init** — `initEditor` zeros state and queries terminal size; `main` ties everything together.

### Key bindings (from `editorProcessKeypress`)

| Key | Action |
|-----|--------|
| `Ctrl-Q` | Quit (requires 3 presses if unsaved) |
| `Ctrl-S` | Save |
| `Ctrl-F` | Find (incremental search) |
| Arrow keys | Move cursor |
| `Page Up/Down` | Scroll by screen height |
| `Home`/`End` | Jump to line start/end |
