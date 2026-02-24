# AGENTS.md - Agent Guidance for Gram Editor

This file provides guidance for agentic coding agents working on the gram codebase.

## Project Overview

Gram is a C terminal text editor (~1400 lines) based on the "Build Your Own Text Editor" tutorial. It features syntax highlighting for C/C++, incremental search, and a minimal terminal UI.

## Build Commands

```sh
make              # Build the gram binary from src/
make clean        # Remove build artifacts
./gram            # Run the editor
./gram [filename] # Open a file in the editor
```

**Compiler flags**: `-Wall -Wextra -pedantic -std=c99`

### Running Tests

```sh
make test         # Run unit tests using Check framework
make test-cov     # Run tests with code coverage (gcov)
```

**Prerequisites**: Install Check framework (`sudo pacman -S check` on Arch, `sudo apt install check` on Debian/Ubuntu).

### Test Structure

Tests are in `test_gram.c` using the Check framework. Current test coverage:

| Module | Coverage |
|--------|----------|
| buffer.c | 91.67% |
| row.c | 95.65% |
| syntax.c | 66.96% |
| **Total** | **80.56%** |

Testable functions include:
- `is_seperator()` - word boundary detection
- `editorRowCxToRx()` - logical to rendered column conversion
- `editorRowRxToCx()` - rendered to logical column conversion
- `abAppend()` / `abFree()` - buffer operations
- Row operations: insert, delete, append, update
- Syntax highlighting: color mapping, file type selection

## File Structure

```
src/
├── gram.h          # Public API (main.h), includes all headers
├── gram_core.h     # Core data structures (editorConfig, erow, enums)
├── gram.c          # Main entry point, global E, init
├── terminal.h/c    # Raw mode, key reading, window size
├── buffer.h/c      # Append buffer utility
├── row.h/c         # Row manipulation (insert/delete rows, update)
├── syntax.h/c      # Syntax highlighting logic
├── filetype.c/h    # HLDB, keyword definitions
├── editor.h/c      # Core editor ops (insert char, delete, newline)
├── io.h/c          # File open/save
├── find.h/c        # Incremental search
├── screen.h/c      # Rendering (draw rows, status bar)
└── input.h/c       # Keypress handling, prompts
```

### Header Organization

- **gram_core.h**: `editorConfig`, `erow`, `abuf`, enums, function prototypes that work with editorConfig
- **module.h/c**: Each module has its own header with public functions

## Code Style Guidelines

### General Conventions

- **Language**: C99 standard
- **File structure**: Multi-file project in `src/` directory
- **Header**: `src/gram.h` contains all public declarations

### Naming Conventions

| Type | Convention | Example |
|------|------------|---------|
| Functions | `camelCase` | `editorReadKey`, `enableRawMode` |
| Structs | `camelCase` | `editorConfig`, `erow` |
| Global vars | Single uppercase letter | `E` (editor config) |
| Enums | PascalCase | `editorKey`, `editorHighlight` |
| Enum values | SCREAMING_SNAKE or PascalCase | `BACKSPACE`, `ARROW_UP` |
| Macros | SCREAMING_SNAKE | `CTRL_KEY(k)`, `GRAM_TAB_STOP` |
| Constants | SCREAMING_SNAKE | `GRAM_VERSION` |

### Types

- Use `int` for most numeric values
- Use `char *` for strings
- Use `unsigned char *` for byte arrays (e.g., highlight arrays)
- Use `size_t` for sizes
- Use `time_t` for timestamps

### Formatting

- **Indentation**: Use tabs (8 columns)
- **Line length**: Keep lines under 80 characters where practical
- **Braces**: K&R style (function opening brace on same line)
- **Spacing**: Space after keywords (`if (`, `while (`), no space after function names

### Comments

- Use Doxygen-style block comments for functions:
  ```c
  /**
   * Brief description of what the function does.
   * More detailed description if needed.
   */
  void functionName();
  ```
- Keep comments concise and descriptive
- Document function parameters and return values for complex functions

### Error Handling

- Return `-1` on error, `0` on success for most functions
- Use `perror()` to print error messages with errno context
- Call `die()` for fatal errors (prints message and exits with status 1)
- Check return values of system calls (terminal ops, file I/O)

### Key Data Structures

- **`struct editorConfig E`** (global): All editor state - cursor position, scroll offsets, screen dimensions, row array, dirty flag, filename, status message, active syntax
- **`erow`**: Single text line - raw `chars`/`size`, rendered `render`/`rsize`, highlight array `hl[]`, multiline comment state
- **`struct abuf`**: Growable byte buffer for batching screen writes
- **`editorSyntax`/`HLDB[]`**: Syntax highlighting definitions

### Cursor Coordinates

- `cx`/`cy`: Logical character positions in `row->chars`
- `rx`: Rendered column position (tabs expanded to spaces)
- Use `editorRowCxToRx()` and `editorRowRxToCx()` to convert between them

### Important Functions

| Function | Purpose |
|----------|---------|
| `enableRawMode()` / `disableRawMode()` | Terminal raw mode |
| `editorReadKey()` | Parse escape sequences |
| `editorRefreshScreen()` | Main render loop |
| `editorProcessKeypress()` | Key dispatch |
| `editorOpen()` | Load file |
| `editorSave()` | Write file |
| `editorPrompt()` | Interactive input |

### Key Bindings

| Key | Action |
|-----|--------|
| `Ctrl-Q` | Quit (3 presses if unsaved) |
| `Ctrl-S` | Save |
| `Ctrl-F` | Find (incremental) |
| Arrow keys | Move cursor |
| `Page Up/Down` | Scroll by screen height |
| `Home`/`End` | Line start/end |

## Development Workflow

1. Edit files in `src/` with changes
2. Run `make` to compile
3. Run `make test` to run unit tests
4. Run `make test-cov` to check test coverage
5. Test manually in a terminal if needed
6. Check for warnings with `-Wall -Wextra -pedantic`

## Adding New Features

When adding features:
1. Place code in appropriate section (see Code Sections)
2. Add function prototype to prototypes section
3. Update section header comment if needed
4. Follow existing naming and formatting patterns
5. Test thoroughly in terminal

## Common Patterns

- Use `realloc()` with `NULL` check for growing arrays
- Use `memset()` to zero-initialize structs
- Use `write()` for terminal output (batch with `abuf`)
- Use `strncmp()` for string prefix matching
- Check `E.syntax == NULL` before applying highlighting
