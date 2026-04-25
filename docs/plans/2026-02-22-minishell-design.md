# Minishell Design Document

**Date:** 2026-02-22
**Team:** Pair project
**Architecture:** Classic 4-phase pipeline (Lexer -> Parser -> Expander -> Executor)
**AST:** Tree-based (bonus-ready for &&, ||, parentheses)

---

## 1. Overview

Build a minimal bash-compatible shell with:
- Prompt + history (readline)
- Tokenization with quote handling
- Recursive descent parser producing a binary AST
- Variable expansion ($VAR, $?) with quote-context awareness
- Pipe chains, redirections (< > >> <<)
- 7 builtins: echo, cd, pwd, export, unset, env, exit
- Signal handling: ctrl-C, ctrl-D, ctrl-\
- Single global variable for signal number

**Data flow:**
```
Input ──→ Lexer ──→ Parser ──→ Expander ──→ Executor ──→ Output
  │         │         │           │            │
  │     "echo $HOME"  │     expand $HOME   fork + execve
  │         │         │     quote removal      │
  │         ↓         │     word splitting      ↓
  │    ┌─────────┐    │           │        ┌────────┐
  │    │ TOK_WORD│    │           ↓        │ child  │
  │    │ "echo"  │    │    argv=["echo",   │ stdout │──→ pipe/file
  │    │ TOK_WORD│    │     "/Users/yuan"] │        │
  │    │ "$HOME" │    │           │        └────────┘
  │    └─────────┘    │           │
  │         │         ↓           │
  │         │    ┌─────────┐      │
  │         └──→ │ AST_CMD │ ←────┘
  │              │ argv[]  │
  │              │ redirs[]│
  │              └─────────┘
  │
  └── readline("minishell$ ")
```

**Expansion order (critical to get right):**
```
  Raw word             State machine          Variable lookup
  ─────────           ────────────           ───────────────
  "hello $HOME"  ──→  track quotes     ──→  $HOME → /Users/yuan
       │              remove quotes          $? → exit_status
       │                   │                 $UNSET → ""
       │                   ↓
       │              Word splitting         Pathname expansion
       │              ──────────────         ──────────────────
       │              (unquoted $VAR         (unquoted * chars)
       │               with spaces)          opendir + readdir
       │                   │                      │
       ↓                   ↓                      ↓
  Final argv:    ["hello", "/Users/yuan"]   ["a.c", "b.c"]
```

---

## 2. Data Structures

### Token
```c
typedef enum e_token_type
{
    TOK_WORD,
    TOK_PIPE,       /* | */
    TOK_REDIR_IN,   /* < */
    TOK_REDIR_OUT,  /* > */
    TOK_HEREDOC,    /* << */
    TOK_APPEND,     /* >> */
    /* Bonus: */
    TOK_AND,        /* && */
    TOK_OR,         /* || */
    TOK_LPAREN,     /* ( */
    TOK_RPAREN,     /* ) */
}   t_token_type;

typedef struct s_token
{
    t_token_type    type;
    char            *value;  /* raw text, quotes preserved for WORDs */
}   t_token;
```

### AST Node
```c
typedef enum e_node_type
{
    AST_CMD,
    AST_PIPE,
    AST_AND,        /* Bonus: && */
    AST_OR,         /* Bonus: || */
    AST_SUBSHELL,   /* Bonus: ( ) */
}   t_node_type;

typedef struct s_redir
{
    t_token_type    type;     /* REDIR_IN, REDIR_OUT, HEREDOC, APPEND */
    char            *target;  /* filename or heredoc delimiter */
    int             quoted;   /* heredoc: was delimiter quoted? */
    char            *heredoc_content;
}   t_redir;

typedef struct s_ast
{
    t_node_type     type;
    /* AST_CMD: */
    t_vec           *argv;   /* t_vec of char* */
    t_vec           *redirs; /* t_vec of t_redir */
    /* AST_PIPE / binary operators: */
    struct s_ast    *left;
    struct s_ast    *right;
}   t_ast;
```

### Shell State
```c
typedef struct s_shell
{
    t_hashmap       *env;
    int             exit_status;
    int             running;
}   t_shell;

/* Single global (subject requirement): */
extern volatile sig_atomic_t g_signal;
```

---

## 3. Lexer

Converts raw input string into `t_vec` of `t_token`.

**Algorithm:** Walk input char by char:
1. Skip whitespace (space, tab)
2. Check for operators (greedy 2-char first): `>>`, `<<`, `&&`, `||`, `>`, `<`, `|`, `(`, `)` — Bonus operators `&&`, `||`, `(`, `)` only enabled in bonus build
3. Otherwise read WORD: accumulate until metachar or end
   - `'` enters single-quote mode (read until closing `'`)
   - `"` enters double-quote mode (read until closing `"`)
   - Quotes do NOT break words; adjacent sections merge

**Errors:** Unclosed quote -> syntax error

**Key behaviors:**
- `echo"hello"` -> one WORD `echo"hello"`
- `>>file` -> APPEND + WORD `file`
- `echo>file` -> WORD `echo` + REDIR_OUT + WORD `file`

---

## 4. Parser

Recursive descent parser consuming token list, producing AST.

**Grammar (mandatory):**
```
pipeline   : command ('|' command)*
command    : (WORD | redirection)+
redirection: ('<' | '>' | '>>' | '<<') WORD
```

**Grammar (bonus — extends mandatory):**
```
list       : pipeline (('&&' | '||') pipeline)*
pipeline   : command ('|' command)*
command    : subshell [redirections] | simple_command
subshell   : '(' list ')'
simple_command : (WORD | redirection)+
redirection: ('<' | '>' | '>>' | '<<') WORD
```

Operator precedence (lowest to highest): `&&`/`||` < `|` < redirections.
`&&` and `||` are left-associative and have equal precedence (evaluated left to right).

**Functions:**
- `parse_pipeline()` -> AST_PIPE tree or single AST_CMD
- `parse_command()` -> AST_CMD with argv + redirs
- `parse_redirection()` -> adds to current command's redir list

**Heredoc:** Read content at parse time, store in `t_redir.heredoc_content`.

**Syntax errors (exit status 2):**
- `|` at start/end
- Consecutive pipes
- Redirect without target word
- Empty command between pipes

Format: `minishell: syntax error near unexpected token 'TOKEN'`

**Bonus parser functions:**
- `parse_list()` -> handles `&&`/`||`: parse first pipeline, then while current token is TOK_AND or TOK_OR, create AST_AND/AST_OR node with left = accumulated tree, right = next pipeline
- `parse_subshell()` -> consume `(`, call `parse_list()` recursively, consume `)` (syntax error if missing). Wrap result in AST_SUBSHELL node. Subshell nodes can have their own redirections attached.
- Entry point changes from `parse_pipeline()` to `parse_list()` in bonus mode

**Bonus syntax errors:**
- Unclosed parenthesis: `(echo hello` -> syntax error near `newline`
- Empty parentheses: `()` -> syntax error near `)`
- `&&` or `||` at start/end -> syntax error
- Consecutive `&&`/`||` without command between

---

## 5. Expander

Walks AST post-parse. For each AST_CMD, expands words and redirect targets.

**Per-word algorithm (state machine):**
- Outside quotes: `$` -> expand, `'` -> single-quote mode, `"` -> double-quote mode
- Single quotes: copy verbatim, no expansion
- Double quotes: `$` -> expand, no word splitting

**Variable expansion:**
- `$?` -> exit status as string
- `$NAME` -> lookup in env hashmap (NAME = `[a-zA-Z_][a-zA-Z0-9_]*`)
- `$` followed by non-name-char -> literal `$`
- `$DIGIT` (e.g. `$1`, `$9`) -> consume the digit, expand to empty string (positional params not supported)

**Word splitting:** Unquoted `$VAR` containing whitespace (space or tab) -> multiple argv entries. Split on both space and tab characters.

**Empty vars:** Unquoted `$UNSET` -> word removed. `"$UNSET"` -> empty string kept.

**Quote removal:** Strip `'` and `"` syntax characters after expansion.

**Heredoc body:** Expand `$VAR`/`$?` unless delimiter was quoted.

**Wildcard expansion (bonus):**
- Runs AFTER word splitting (the full order is: variable expansion → quote removal → word splitting → wildcard expansion)
- Scan each resulting word for unquoted `*` characters
- Only applies to UNQUOTED `*` — `'*'` and `"*"` remain literal
- Match against files in the CURRENT working directory only (no path component matching)
- Use `opendir(".")` + `readdir()` loop, compare each entry against the glob pattern
- Pattern matching: `*` matches zero or more characters. `*.c` matches all .c files. `test*` matches all files starting with "test". `*` alone matches all non-hidden files.
- Hidden files (starting with `.`) are NOT matched unless the pattern explicitly starts with `.`
- If no files match, keep the literal `*` pattern as-is (do NOT error)
- Matched filenames are sorted alphabetically and each becomes a separate argv entry
- Wildcard expansion is the LAST step before final argv assembly. Full expansion order: variable expansion → quote removal → word splitting → pathname expansion (globbing). This matches POSIX/bash order.
- Track which `*` chars were inside quotes during the expansion state machine so they are excluded from globbing
- Unquoted `$VAR` containing `*` IS glob-expanded (matches bash: `A="*"; echo $A` lists files). Only `"$VAR"` prevents globbing.

---

## 6. Executor

### Pipeline execution (`AST_PIPE`)
1. Create `pipe()` fd pair
2. Fork left child: stdout -> pipe write, execute left subtree
3. Fork right child: stdin -> pipe read, execute right subtree
4. Parent: close pipe fds, waitpid both, exit status = right child's status

Chained pipes handled by AST structure:
```
      PIPE
     /    \
   CMD(a)  PIPE
          /    \
        CMD(b) CMD(c)
```

**Pipe fd wiring for `a | b | c`:**
```
             pipe1              pipe2
         ┌────┴────┐       ┌────┴────┐
         │         │       │         │
  ┌──────▼──┐  ┌───▼───────▼──┐  ┌──▼──────┐
  │ child 1 │  │   child 2    │  │ child 3  │
  │  cmd a  │  │    cmd b     │  │  cmd c   │
  │         │  │              │  │          │
  │ stdout→─┘  └─→stdin       │  └─→stdin   │
  │  pipe1[1]  │  pipe1[0]    │  │ pipe2[0] │
  │         │  │  stdout→─────┘  │          │
  │         │  │  pipe2[1]    │  │  stdout  │──→ terminal
  └─────────┘  └──────────────┘  └──────────┘

  Parent: close ALL pipe fds, waitpid all children
  Exit status = child 3's exit status (rightmost)
```

### Command execution (`AST_CMD`)

**Builtin without pipe:** Execute in current process, save/restore fds for redirections.

**Bare redirections (no command):** When a command node has redirections but empty argv (e.g. `> file`), still process all redirections (creating/truncating files) but do not exec. Use fork to avoid corrupting the shell's own fds, or save/restore STDIN/STDOUT around redirection setup.

**External or builtin in pipe:**
1. Fork child
2. Child: set up redirections (left to right), then execve or call builtin
3. Parent: waitpid, capture status

**Critical:** All forked children must call `_exit()`, never `exit()`. Using `exit()` in children flushes stdio buffers that the parent will also flush, causing duplicate output.

### Redirection setup (left to right)
- `<` -> `open(O_RDONLY)`, `dup2(fd, STDIN)`
- `>` -> `open(O_WRONLY|O_CREAT|O_TRUNC, 0644)`, `dup2(fd, STDOUT)`
- `>>` -> `open(O_WRONLY|O_CREAT|O_APPEND, 0644)`, `dup2(fd, STDOUT)`
- `<<` -> write content to pipe, `dup2(pipe_read, STDIN)`

### PATH resolution
1. Contains `/` -> use as-is
2. Split `$PATH` by `:`, for each `dir/cmd`: check `access(F_OK)` first (file exists?), then `access(X_OK)` (executable?). If file exists but not executable -> "Permission denied", exit 126. If no match found in any PATH dir -> "command not found", exit 127
3. PATH unset -> "No such file or directory", exit 127
4. Empty PATH components (from leading/trailing/consecutive `:` in PATH) mean current directory `.`

### Exit status mapping
| Scenario | Status |
|----------|--------|
| Success | 0 |
| General error | 1 |
| Syntax error | 2 |
| Permission denied | 126 |
| Command not found | 127 |
| SIGINT | 130 |
| SIGQUIT | 131 |

### Bonus: `&&` / `||` execution (`AST_AND`, `AST_OR`)
- `AST_AND`: execute left subtree. If exit_status == 0 (success), execute right subtree. Otherwise skip right subtree. Final exit_status is the last executed command's status.
- `AST_OR`: execute left subtree. If exit_status != 0 (failure), execute right subtree. Otherwise skip right subtree. Final exit_status is the last executed command's status.
- Short-circuit evaluation: right side is only executed when the condition requires it.
- Mixed chains: `a && b || c` parses as `OR(AND(CMD(a), CMD(b)), CMD(c))` — evaluated left to right.

### Bonus: Subshell execution (`AST_SUBSHELL`)
- Fork a child process.
- Child: Apply any redirections attached to the subshell node FIRST. Then execute the subshell's subtree (the `list` inside the parentheses). Call `_exit(exit_status)`.
- Parent: waitpid, capture exit status.
- Environment changes inside subshell do NOT affect parent (same as builtins in pipes).
- Redirections on the subshell apply to the entire group: `(echo a; echo b) > file` writes both outputs to file.

**AST structure examples:**
```
a && b || c:      a | b && c | d:       (a && b) | c:
      OR                AND               PIPE
     /   \             /    \             /    \
   AND    CMD(c)    PIPE    PIPE       SUBSHELL CMD(c)
  /   \            /   \   /   \         |
CMD(a) CMD(b)  CMD(a) CMD(b) CMD(c) CMD(d)   AND
                                             /   \
                                          CMD(a) CMD(b)
```

---

## 7. Builtins

All: `int builtin_NAME(char **argv, t_shell *shell);`

### echo [-n] [args...]
- Leading args matching `-n+` suppress newline
- First non-`-n+` arg starts output
- Args joined by single space

### cd [path]
- No args -> `$HOME` (error if unset)
- Error format: `minishell: cd: PATH: strerror(errno)` (include the failing path)
- `cd -` -> `$OLDPWD`, print new dir
- Updates `PWD` and `OLDPWD`

### pwd
- Print `getcwd()`, exit 0

### export [name[=value]...]
- No args -> sorted `declare -x NAME="value"` display
- Validate names: `[a-zA-Z_][a-zA-Z0-9_]*`
- `export VAR=val=ue` -> name=VAR, value=val=ue
- `export VAR` (no `=`) -> mark as exported but no value; tracked in hashmap with NULL value sentinel
- Export-only vars appear in `export` display as `declare -x NAME` (no `="value"` part)
- Export-only vars are NOT included in `env` output or `env_to_array()` for execve

### unset [name...]
- Remove from env, nonexistent is not an error

### env
- Print all env vars with values as `KEY=value`

### exit [n]
- Print "exit" to stderr
- Numeric -> exit `n % 256`
- Non-numeric -> "numeric argument required", exit 255
- Too many args -> error, do NOT exit

---

## 8. Signal Handling

**Global:** `volatile sig_atomic_t g_signal;`

**Signal mode transitions:**
```
                    ┌──────────────┐
        ┌──────────→│  INTERACTIVE │←──────────┐
        │           │              │            │
        │           │ SIGINT: flag │            │
        │           │ SIGQUIT: IGN │            │
        │           └──────┬───────┘            │
        │                  │                    │
        │        ┌─────────┼─────────┐          │
        │        │ fork()  │ heredoc │          │
        │        ↓         ↓         │          │
   waitpid  ┌────────┐ ┌────────┐   │          │
   returns  │  EXEC  │ │HEREDOC │   │     done/ │
        │   │ parent │ │  mode  │   │     SIGINT│
        │   │        │ │        │   │          │
        │   │INT:IGN │ │INT:flag│   │          │
        │   │QUIT:IGN│ │+close  │   │          │
        │   └────┬───┘ │ stdin  │   │          │
        │        │     │QUIT:IGN│   │          │
        └────────┘     └────┬───┘   │          │
                            └───────┴──────────┘
                          restore stdin
                          + signals

  In forked CHILD (before execve):
  ┌────────┐
  │ CHILD  │   SIGINT: SIG_DFL
  │  mode  │   SIGQUIT: SIG_DFL
  └────────┘
```

### Interactive prompt mode
- SIGINT handler: ONLY set `g_signal = sig` and `write(1, "\n", 1)` (both async-signal-safe). Do NOT call `rl_on_new_line`, `rl_replace_line`, `rl_redisplay` inside the handler — these are not async-signal-safe. Instead, after `readline()` returns, check `g_signal` and call the readline functions from the main loop.
- SIGQUIT -> SIG_IGN
- ctrl-D (EOF from readline returning NULL) -> print "exit" to stderr, exit shell

### Execution mode (child running)
- Parent: SIGINT/SIGQUIT -> SIG_IGN
- Child: SIGINT/SIGQUIT -> SIG_DFL

### Heredoc mode
- Uses a SEPARATE signal handler from interactive mode (no readline calls)
- Before entering heredoc reading: save STDIN with `saved_stdin = dup(STDIN_FILENO)`
- SIGINT handler: set `g_signal = sig`, `write(1, "\n", 1)`, then `close(STDIN_FILENO)` to force the heredoc read to fail and return
- After heredoc reading completes (normal or interrupted): restore STDIN with `dup2(saved_stdin, STDIN_FILENO)` and `close(saved_stdin)`. Without this, readline will fail because STDIN is closed.
- SIGQUIT -> SIG_IGN
- After heredoc returns, check `g_signal`: if set, discard heredoc content and return to prompt with exit_status=130

---

## 9. Environment Management

- Copy `envp[]` into `t_hashmap` at startup: split each `KEY=value` string, store `ft_strdup(value)` as the value
- `env_to_array()`: convert hashmap back to `char **` for `execve()` — skip entries with NULL value (export-only vars)
- Export-only vars (no value): stored in hashmap with NULL value. Appear in `export` display but NOT in `env` output or execve array
- The hashmap's `del` function is `free` since all values are `ft_strdup`'d strings (or NULL for export-only)

---

## 10. Project Structure

```
minishell/
├── Makefile
├── includes/
│   └── minishell.h
├── libft/ (with hashmap from ylib)
├── srcs/
│   ├── main.c
│   ├── lexer/
│   │   ├── lexer.c
│   │   └── lexer_utils.c
│   ├── parser/
│   │   ├── parser.c
│   │   ├── parser_redir.c
│   │   └── heredoc.c
│   ├── expander/
│   │   ├── expander.c
│   │   ├── expand_var.c
│   │   └── expand_utils.c
│   ├── executor/
│   │   ├── executor.c
│   │   ├── exec_cmd.c
│   │   ├── exec_redir.c
│   │   └── exec_path.c
│   ├── builtins/
│   │   ├── builtin_echo.c
│   │   ├── builtin_cd.c
│   │   ├── builtin_pwd.c
│   │   ├── builtin_export.c
│   │   ├── builtin_unset.c
│   │   ├── builtin_env.c
│   │   └── builtin_exit.c
│   ├── env/
│   │   ├── env_init.c
│   │   └── env_utils.c
│   ├── signals/
│   │   └── signals.c
│   ├── utils/
│   │   ├── error.c
│   │   └── cleanup.c
│   └── bonus/
│       ├── wildcard.c
│       └── wildcard_match.c
└── tests/ (not submitted)
```

---

## 11. Testing Strategy

### Unit tests (C)
- Lexer: tokenize strings, verify token count/types/values
- Parser: verify AST structure for various inputs
- Expander: verify expansion results

### Integration tests (bash scripts)
Compare minishell output against bash for:
- Basic commands, arguments, quoting
- Pipes, redirections, heredocs
- All builtins with edge cases
- Environment variable expansion
- Signal behavior
- Error messages and exit codes

### Edge case categories
- Empty input, whitespace only
- Unclosed quotes
- Invalid pipe/redirect syntax
- Empty commands, empty strings as commands
- Multiple redirections
- Heredoc with expansion, without expansion
- Variable edge cases ($, $?, $UNSET, concatenation)
- Exit with overflow, non-numeric, too many args
- cd with unset HOME, cd -, too many args
- export display format, invalid names
- Builtins in pipes (subshell behavior)
- $DIGIT expansion ($0, $1, $9 -> empty)
- Bare redirections with no command (> file, < file)
- PATH with permission denied vs not found (exit 126 vs 127)
- Word splitting on tabs (not just spaces)
- Export-only variables (export VAR without =)
- Bonus: `&&` short-circuit (right side skipped on failure)
- Bonus: `||` short-circuit (right side skipped on success)
- Bonus: Mixed `&&`/`||` chains with correct precedence
- Bonus: Parentheses grouping `(a && b) || c`
- Bonus: Nested parentheses `((a))`
- Bonus: Subshell isolation (env changes don't leak)
- Bonus: Redirections on subshell groups
- Bonus: Wildcard `*` matching files in current directory
- Bonus: Wildcard with prefix/suffix (`*.c`, `test*`)
- Bonus: Wildcard no match keeps literal
- Bonus: Quoted `*` is literal (`'*'`, `"*"`)
- Bonus: Hidden files not matched by bare `*`
- Bonus: Syntax errors for unclosed parens, empty parens, dangling `&&`/`||`

---

## 12. Bash Reference Behaviors

### Expansion does NOT re-parse
```bash
export PIPE="|"
echo hello $PIPE cat  # prints: hello | cat (literal)
```

### Redirect ordering matters
```bash
echo hello > file1 > file2
# file1 created but empty, file2 gets "hello"
```

### Builtins in pipes run in subshell
```bash
export X="before"
export X="after" | cat
echo $X  # "before" (export ran in subshell)
```

### echo -n parsing
```bash
echo -nnn hello   # "hello" (no newline, -nnn is valid)
echo -nnna hello  # "-nnna hello\n" (-nnna is not valid flag)
```

### Bonus: && and || short-circuit
```bash
false && echo "not printed"  # nothing (right side skipped)
true || echo "not printed"   # nothing (right side skipped)
false || echo "printed"      # "printed"
true && echo "printed"       # "printed"
```

### Bonus: Parentheses create subshell
```bash
X=before
(export X=after)
echo $X  # "before" (subshell changes don't affect parent)
```

### Bonus: Subshell redirections
```bash
(echo a; echo b) > file
cat file  # "a\nb"
```

### Bonus: Wildcard expansion
```bash
echo *.c          # lists all .c files alphabetically
echo "*"          # prints literal *
echo '*'          # prints literal *
echo *.nonexistent  # prints literal *.nonexistent (no match)
echo .*           # lists hidden files (. and ..)
```

---

## 13. Memory Management Strategy

### Ownership Rules
- **Tokens:** The lexer allocates token values (`ft_strdup`). The parser copies what it needs into the AST. `free_tokens()` frees all token values and the vec after parsing.
- **AST:** The parser allocates AST nodes, argv strings (`ft_strdup`), redir targets, and heredoc content. `free_ast()` recursively frees everything. The expander modifies the AST in-place, freeing old strings before replacing with new ones.
- **Environment:** The hashmap owns all values. Values are `ft_strdup`'d strings (or NULL for export-only). The hashmap's `del` callback is `free`, so `ft_hashmap_set` (overwrite) and `ft_hashmap_del` automatically free old values.
- **env_to_array:** Produces a `char**` array where each string is `ft_strjoin`'d. The caller frees the entire array after execve fails (on success, the process is replaced so no cleanup needed).

### Lifecycle per command
```
┌─ readline() ─→ line (owned by readline, freed by us)
│
├─ tokenize(line) ─→ tokens vec (freed after parse)
│
├─ parse(tokens) ─→ AST tree
│  └─ tokens freed here
│
├─ expand_ast(AST) ─→ AST modified in-place
│  └─ old argv strings freed, new ones allocated
│
├─ execute_ast(AST)
│  ├─ env_to_array() ─→ char** (freed after execve fails)
│  └─ pipe fds, redirected fds: all closed on every path
│
├─ free_ast(AST) ─→ entire tree freed
│
└─ free(line) ─→ readline buffer freed
```

### Error path cleanup rules
1. **Every `malloc`/`ft_strdup`/`ft_strjoin` must have a matching `free` on ALL paths** (success, error, signal interrupt).
2. **File descriptors:** Every `open()`, `pipe()`, and `dup()` must be `close()`d. On error, close fds before returning.
3. **Partial AST:** If the parser fails mid-construction, `free_ast()` must handle NULL fields gracefully (check before freeing).
4. **Expander argv swap:** When building a new argv vec, free old strings individually, then free old vec. Do NOT free strings that are reused in the new vec.
5. **Fork failure:** Close pipe fds in parent, print error, continue.
6. **Heredoc SIGINT:** Free partial heredoc content, restore STDIN from saved fd.

### Dangerous patterns to avoid
- **Double free in expander:** When replacing argv entries, ensure each string is freed exactly once. Track ownership carefully.
- **Use-after-free:** Never use AST data after `free_ast()`. Never use token values after `free_tokens()`.
- **Dangling fds:** After `dup2(fd, STDIN)`, always `close(fd)`. After `dup(STDIN)` to save, always `close(saved_fd)` after restoring.
- **`exit()` in children:** Use `_exit()` to avoid double-flushing stdio buffers and running atexit handlers that free parent's memory.
- **readline's memory:** `readline()` allocates the returned string. We must `free()` it. `add_history()` copies the string, so we can free immediately after.

### Leak checking
- **macOS:** `leaks --atExit -- ./minishell` with a series of commands
- **Linux:** `valgrind --leak-check=full ./minishell`
- **readline leaks:** readline itself leaks memory (acknowledged by subject). Suppress these in leak reports. Only YOUR code must be leak-free.

---

## 14. 42 Norm Compliance Guide

### Function constraints
- **Max 25 lines** per function body (excluding the opening `{` and closing `}`)
- **Max 5 functions** per `.c` file (including static functions)
- **Max 4 parameters** per function — use structs to group related params if needed

### Splitting strategy
If a function exceeds 25 lines, extract helper functions. Common splits:
- **Lexer:** `tokenize` → `read_word`, `read_operator`, `skip_quote`
- **Parser:** `parse_command` → `parse_word_token`, `parse_redir_token`
- **Expander:** `expand_word` → `expand_dollar`, `handle_quotes`, `build_result`
- **Executor:** `execute_cmd` → `exec_builtin_direct`, `exec_external`, `exec_bare_redir`

If a file exceeds 5 functions, split into `module.c` + `module_utils.c`.

### Variable declarations
```c
/* CORRECT: */
int     i;
char    *str;

i = 0;
str = ft_strdup("hello");

/* WRONG: */
int i = 0;           /* assignment in declaration */
char *str = "hello"; /* assignment in declaration */
```

### Loop style
```c
/* CORRECT: while loop */
i = 0;
while (i < n)
{
    process(arr[i]);
    i++;
}

/* WRONG: for loop (forbidden by norm) */
for (i = 0; i < n; i++)
    process(arr[i]);
```

### Comment style
```c
/* CORRECT: block comments */
/* This function handles redirections */

/* WRONG: line comments */
// This function handles redirections
```

### Header structure
- Every `.c` file needs the 42 header (generated by the `Stdheader` plugin)
- Header guards: `#ifndef FILENAME_H` / `# define FILENAME_H` / `#endif`
- Max 5 function prototypes visible from outside per file (but static helpers don't count toward the external limit, only the per-file total)
