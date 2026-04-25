# Minishell Implementation Plan

> **For Claude:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Build a fully functional bash-compatible shell that handles pipes, redirections, heredocs, variable expansion, 7 builtins, and signals.

**Architecture:** Classic 4-phase pipeline (Lexer -> Parser -> Expander -> Executor) with a tree-based AST. Each phase is an independent module. Environment stored in a hashmap (ported from ylib). Single global variable for signal handling.

**Tech Stack:** C (42 Norm), libft (with hashmap, t_vec, ft_printf), readline library, POSIX APIs (fork, execve, pipe, dup2, waitpid, sigaction).

**42 Norm Constraints:**
- Max 25 lines per function body (not counting braces)
- Max 5 functions per .c file
- Max 4 parameters per function
- No `for` loops (use `while`)
- No `//` comments (use `/* */`)
- Variables declared at top of function only
- No assignments in declarations (declare and assign separately)
- Function names prefixed with module name for clarity

---

## Task 0: Port Hashmap to libft and Set Up Project Skeleton

**Files:**
- Copy 6 hashmap .c files + internal header from `../ylib/srcs/ft_hashmap/` to `libft/`: `ft_hashmap_new.c`, `ft_hashmap_set.c`, `ft_hashmap_get.c`, `ft_hashmap_del.c`, `ft_hashmap_iter.c`, `ft_hashmap_grow.c`, `ft_hashmap_internal.h`
- Modify `libft/libft.h` -- add `t_hashmap` struct typedef and all 9 function prototypes after the vector section
- Modify `libft/Makefile` -- add 6 hashmap .c files to SRCS
- Create `includes/minishell.h` -- all type definitions (tokens, AST, shell state, redir) and function prototypes
- Create `srcs/main.c` -- shell loop skeleton
- Create root `Makefile` -- compiles libft then minishell, links readline
- Create `srcs/env/env_init.c` -- environment initialization stub
- Create `srcs/signals/signals.c` -- minimal signal handlers
- Create `srcs/utils/error.c` -- error printing utilities

**Logic:**

The hashmap uses chained buckets (each bucket is a `t_vec` of `t_hashmap_entry`), djb2 hash function, and auto-grows at 75% load factor. The `del` callback is called on values when overwriting or deleting entries. Copy all 6 source files and the internal header from ylib without modification. Add the `t_hashmap` struct definition and 9 function prototypes (`ft_hashmap_new`, `ft_hashmap_free`, `ft_hashmap_clear`, `ft_hashmap_set`, `ft_hashmap_get`, `ft_hashmap_has`, `ft_hashmap_del`, `ft_hashmap_iter`, `ft_hashmap_size`) to `libft.h` after the vector section, before the character classification section.

The `includes/minishell.h` header defines all shared types and prototypes for the entire project. Include the following type definitions:
- `t_token_type` enum with 6 values: `TOK_WORD`, `TOK_PIPE`, `TOK_REDIR_IN`, `TOK_REDIR_OUT`, `TOK_HEREDOC`, `TOK_APPEND`.
- `t_token` struct with `type` (t_token_type) and `value` (char pointer, raw text with quotes preserved for WORDs, NULL for operators).
- `t_node_type` enum with `AST_CMD` and `AST_PIPE`.
- `t_redir` struct with `type` (t_token_type for the redirect kind), `target` (filename or heredoc delimiter string), `quoted` (int flag indicating whether the heredoc delimiter was quoted), and `heredoc_content` (char pointer for heredoc body text).
- `t_ast` struct with `type` (t_node_type), `argv` (t_vec pointer of char pointers for AST_CMD), `redirs` (t_vec pointer of t_redir for AST_CMD), `left` and `right` (t_ast pointers for AST_PIPE and binary operators).
- `t_shell` struct with `env` (t_hashmap pointer), `exit_status` (int), and `running` (int flag).
- Extern declaration: `volatile sig_atomic_t g_signal`.
- Function prototypes for all modules (lexer, parser, expander, executor, builtins, env, signals, utils). These will be added incrementally as each module is built but the header structure should be in place.

The `srcs/main.c` file implements the shell entry point and main REPL loop. The `main` function takes the standard `argc`, `argv`, `envp` parameters. Initialize the shell by calling `env_init(envp)` to copy the environment into a hashmap with capacity 64 and `free` as the value destructor. Set `exit_status` to 0 and `running` to 1. Enter a while loop that continues while `running` is true. On each iteration: call `setup_signals_interactive()`, call `readline("minishell$ ")` to get a line. If readline returns NULL (ctrl-D), print "exit\n" to stderr and break out of the loop. If the line is non-empty, call `add_history(line)`. After processing the line (in later tasks, the full pipeline goes here), free the line. After the loop, free the hashmap with `ft_hashmap_free`, call `rl_clear_history()`, and return `exit_status`.

The `srcs/env/env_init.c` stub provides `env_init(envp)` which creates a new hashmap with capacity 64 and `free` as the del callback. It iterates through each string in the envp array, finds the first `=` character, extracts the key as a substring from the start up to (not including) the `=`, and stores the value as `ft_strdup` of everything after the `=`. Returns the populated hashmap pointer.

The `srcs/signals/signals.c` stub provides `setup_signals_interactive()` using `sigaction`. The SIGINT handler function ONLY sets `g_signal = sig` and calls `write(1, "\n", 1)` -- these are both async-signal-safe operations. It must NOT call `rl_on_new_line`, `rl_replace_line`, or `rl_redisplay` inside the handler since those are not async-signal-safe. SIGQUIT is set to SIG_IGN. After readline returns in the main loop, the code checks `g_signal` and handles the readline redisplay there. The `g_signal` global variable is defined in this file as `volatile sig_atomic_t g_signal = 0`.

The `srcs/utils/error.c` provides two error functions: `print_error(prefix, msg)` writes `minishell: prefix: msg\n` to stderr using `ft_putstr_fd` or write. `print_syntax_error(token)` writes `minishell: syntax error near unexpected token 'token'\n` to stderr, where `token` is the string representation of the offending token (or `newline` if at end of input).

The root `Makefile` follows standard 42 conventions with targets: `NAME = minishell`, `all`, `clean`, `fclean`, `re`. It compiles libft first via `$(MAKE) -C libft`. Source files are listed with paths under `srcs/`. Object files go in an `objs/` directory mirroring the `srcs/` structure. Compiler flags: `-Wall -Wextra -Werror`. Link flags: `-Llibft -lft -lreadline`. On macOS with Homebrew readline, add `-I/opt/homebrew/opt/readline/include` to CFLAGS and `-L/opt/homebrew/opt/readline/lib` to LDFLAGS. Include path: `-Iincludes -Ilibft`.

**Architecture Decisions:**
- Using a hashmap for environment variables provides O(1) average lookup time, which is important since `$VAR` expansion happens frequently. The chained-bucket design handles collisions gracefully.
- Storing all type definitions in a single `minishell.h` header keeps the include structure simple and avoids circular dependencies between modules.
- The single global `g_signal` variable satisfies the 42 subject requirement of only one global variable. Using `volatile sig_atomic_t` ensures correct behavior with signal handlers.
- Signal handler does minimal work (set flag + write) to remain async-signal-safe. Readline redisplay logic is handled in the main loop after readline returns.

**Testing:**
- `make -C libft re` compiles without errors or warnings
- `make re` in root compiles and links minishell successfully
- `./minishell` displays the prompt `minishell$ ` and waits for input
- Typing any text and pressing Enter shows a new prompt (no processing yet)
- Pressing ctrl-D at empty prompt prints "exit" to stderr and exits the shell
- Pressing ctrl-C shows a newline and a new prompt
- Pressing ctrl-\ does nothing (SIGQUIT ignored)
- Running `echo $?` after the shell exits returns 0

**Edge Cases:**
- envp is NULL or empty -- hashmap is created but empty, shell still functions
- envp entries without `=` sign -- skip malformed entries
- Very large environment -- hashmap auto-grows at 75% load factor
- readline returns NULL on ctrl-D -- must print "exit" and clean up properly

**Commit:** `feat: set up project skeleton with hashmap, main loop, and signals`

---

## Task 1: Lexer

**Files:**
- Create `srcs/lexer/lexer.c` -- main `tokenize()` function and operator/word reading helpers
- Create `srcs/lexer/lexer_utils.c` -- quote validation and token creation/cleanup helpers
- Update root Makefile SRCS to include the two new lexer files
- Update `includes/minishell.h` with lexer function prototypes

**Logic:**

The `tokenize(input)` function walks the input string character by character, producing a `t_vec` of `t_token`. It allocates a new `t_vec` to hold tokens, then enters a while loop that processes characters until the null terminator.

Step 1 -- Skip whitespace: If the current character is a space or tab, advance the position and continue. These characters serve only as delimiters between tokens and are not themselves tokenized.

Step 2 -- Detect operators (greedy, check 2-char operators first): Check if the current position starts a 2-character operator by examining both the current and next characters. `>>` produces a `TOK_APPEND` token. `<<` produces a `TOK_HEREDOC` token. If no 2-character match, check single-character operators: `>` produces `TOK_REDIR_OUT`, `<` produces `TOK_REDIR_IN`, `|` produces `TOK_PIPE`. All operator tokens have NULL value fields. Advance the position past the operator characters (2 for double-char, 1 for single-char).

Step 3 -- Read WORD token: If the current character is not whitespace, not an operator character, and not null, it begins a WORD. Accumulate characters into a dynamically-growing buffer (using a char pointer with tracked length and capacity, or by pre-scanning to determine length) until hitting whitespace, an operator character, or end of input. During accumulation, handle quotes as follows:

- On encountering a single-quote `'`: enter single-quote mode. Copy the opening `'` into the buffer. Continue copying ALL subsequent characters (including spaces, tabs, operator chars -- everything is literal inside single quotes) until finding the matching closing `'`. Copy the closing `'` into the buffer. If no closing `'` is found before end of input, the tokenizer must return NULL to indicate an unclosed quote syntax error. The caller should print the error message.
- On encountering a double-quote `"`: enter double-quote mode. Copy the opening `"` into the buffer. Continue copying all characters until finding the matching closing `"`. Copy the closing `"` into the buffer. If no closing `"` is found before end of input, return NULL (unclosed quote error).
- Quotes do NOT break words. Adjacent quoted and unquoted sections merge into a single token: `echo"hello"'world'` produces ONE token with the value `echo"hello"'world'`. The raw quote characters are preserved in the token value -- the expander will strip them later during quote removal.

Helper functions (each kept within the 25-line norm limit):
- `is_metachar(c)`: returns true (1) if the character is a space, tab, pipe `|`, less-than `<`, greater-than `>`, or null terminator `\0`. These characters always break a word in the unquoted context.
- `read_word(input, pos)`: starting at the given position, reads a complete WORD token by accumulating characters. Calls the quote-skipping helpers when quote characters are encountered. Returns a `t_token` with type `TOK_WORD` and the accumulated value string. Returns a token with NULL value if an unclosed quote is detected.
- `read_operator(input, pos)`: examines the character(s) at the given position and returns the appropriate operator token. Advances the position pointer past the operator.
- `skip_single_quote(input, pos)`: given a position pointing at a single-quote character, advances past the matching closing single-quote. Returns the new position. Returns -1 if no closing quote is found (unclosed quote error).
- `skip_double_quote(input, pos)`: same as above for double-quotes. Advances past the matching closing double-quote. Returns -1 if unclosed.
- `create_token(type, value)`: allocates a new `t_token`, sets its type and value (ft_strdup of value if not NULL), returns it.
- `free_tokens(tokens)`: iterates through all tokens in the vec, frees each token's value string (if not NULL), then frees the vec itself. Used for cleanup on error paths and after parsing consumes the tokens.

**Architecture Decisions:**
- Preserving raw quote characters in token values (instead of stripping them here) is a deliberate choice. The expander needs to know which sections were quoted to make word-splitting and variable expansion decisions. Stripping happens as the final step of expansion.
- Returning NULL from `tokenize` on unclosed quotes (rather than producing partial tokens) simplifies error handling in the caller. The caller checks for NULL, prints the appropriate error, sets exit status to 2, and continues to the next prompt.
- The lexer does NOT validate syntax (e.g., consecutive pipes or redirect without target). That responsibility belongs to the parser. The lexer's only error condition is unclosed quotes.

**Testing:**
- `echo hello world` produces 3 WORD tokens with values "echo", "hello", "world"
- `cat < in | grep foo > out` produces 8 tokens: WORD("cat"), REDIR_IN, WORD("in"), PIPE, WORD("grep"), WORD("foo"), REDIR_OUT, WORD("out")
- `echo "hello world"` produces 2 WORD tokens: "echo" and `"hello world"` (quotes preserved in value)
- `echo 'single quote'` produces 2 WORD tokens: "echo" and `'single quote'`
- `>>file` produces 2 tokens: APPEND and WORD("file")
- `echo"hello"` produces 1 WORD token with value `echo"hello"` (no space between, so they merge)
- `echo>file` produces 3 tokens: WORD("echo"), REDIR_OUT, WORD("file") (operator breaks word)
- `echo "unclosed` returns NULL (unclosed double-quote error)
- `echo 'unclosed` returns NULL (unclosed single-quote error)
- Empty string `""` as input produces an empty token vec (not NULL)
- Whitespace-only input `"   "` produces an empty token vec
- `|` alone produces 1 PIPE token
- `<<EOF` produces HEREDOC and WORD("EOF")
- `echo "hello 'inner' world"` produces 2 tokens: WORD("echo") and WORD containing the entire double-quoted string with embedded single quotes

**Edge Cases:**
- Input containing only whitespace returns empty vec, not NULL
- Adjacent quotes of different types merge: `'a'"b"'c'` is one token
- Empty quotes: `""` and `''` are valid WORD tokens with values `""` and `''` respectively
- Operator immediately after word with no space: `echo|cat` produces WORD("echo"), PIPE, WORD("cat")
- Multiple consecutive operators: `>>|` produces APPEND, PIPE -- lexer tokenizes them, parser validates

**Commit:** `feat: implement lexer with quote handling`

---

## Task 2: Parser

**Files:**
- Create `srcs/parser/parser.c` -- `parse()` entry point, `parse_pipeline()`, `parse_command()`
- Create `srcs/parser/parser_redir.c` -- `parse_redirection()` and syntax validation helpers
- Create `srcs/parser/heredoc.c` -- heredoc content reading at parse time
- Update root Makefile SRCS to include the three new parser files
- Update `includes/minishell.h` with parser function prototypes

**Logic:**

The parser is a recursive descent parser that consumes the flat token list produced by the lexer and builds a tree-shaped AST. It uses a position cursor (integer index into the token vec) that advances as tokens are consumed.

**Grammar:**
```
pipeline   : command ('|' command)*
command    : (WORD | redirection)+
redirection: ('<' | '>' | '>>' | '<<') WORD
```

**AST construction examples:**
```
Input: echo hello | grep h | wc -l

Tokens: [WORD:echo] [WORD:hello] [PIPE] [WORD:grep] [WORD:h] [PIPE] [WORD:wc] [WORD:-l]
                                   │                            │
                              parse_pipeline                parse_pipeline
                                   │                            │
                                   ↓                            ↓
                              ┌────────┐                   ┌────────┐
                              │AST_PIPE│                   │AST_PIPE│
                              ├────┬───┤                   ├────┬───┤
                              │left│rgt│                   │left│rgt│
                              └─┬──┴─┬─┘                   └─┬──┴─┬─┘
                                │    │                       │    │
                   ┌────────────┘    └──────────┐            │    │
                   ↓                            ↓            ↓    ↓
              ┌─────────┐                  ┌────────┐    (CMD   (CMD
              │ AST_CMD │                  │AST_PIPE│     grep    wc)
              │echo,hello│                 ├────┬───┤
              └─────────┘                  │left│rgt│
                                           └─┬──┴─┬─┘
                                             ↓    ↓
                                          (CMD  (CMD
                                          grep   wc)
                                            h   -l)

Final tree (right-leaning):
          PIPE
         ╱    ╲
   CMD(echo   PIPE
    hello)   ╱    ╲
        CMD(grep  CMD(wc
          h)       -l)
```

`parse(tokens, shell)` is the entry point. If the tokens vec is NULL or empty, return NULL (no AST to build, not an error). Call `parse_pipeline()` with a position cursor initialized to 0. After `parse_pipeline` returns, verify that all tokens have been consumed (position equals token count). If tokens remain unconsumed, it indicates a syntax error. On any syntax error, call `print_syntax_error()` with the offending token's value (or "newline" if at end), set `shell->exit_status = 2`, free any partially-built AST, and return NULL.

`parse_pipeline(tokens, pos)` parses a complete pipeline. It first calls `parse_command()` to get the leftmost command. Then it enters a while loop: while the current token is `TOK_PIPE`, advance past the pipe token and call `parse_command()` to get the next command. Create a new `AST_PIPE` node with `left` pointing to the accumulated tree so far and `right` pointing to the newly parsed command. This builds a left-leaning tree. However, for the standard minishell pattern, it may be more natural to build right-leaning: `a | b | c` becomes `PIPE(CMD(a), PIPE(CMD(b), CMD(c)))`. Choose right-leaning to simplify pipe execution (the right child can recursively create its own pipe). To achieve right-leaning: parse the first command, then if a pipe follows, advance past it, recursively call `parse_pipeline()` for the rest, and create a PIPE node with left = first command and right = recursive result.

Syntax validation for pipes:
- If the very first token is `TOK_PIPE`, that is a syntax error: `near unexpected token '|'`.
- If after consuming a pipe token the next token is another pipe or end of tokens, that is a syntax error: `near unexpected token '|'` or `near unexpected token 'newline'`.

`parse_command(tokens, pos)` parses a single simple command. Allocate a new `AST_CMD` node with an empty `argv` vec (for char pointers) and an empty `redirs` vec (for t_redir structs). Enter a loop that processes tokens until hitting a `TOK_PIPE`, reaching the end of the token list, or encountering an error:
- If the current token is a redirection operator (`TOK_REDIR_IN`, `TOK_REDIR_OUT`, `TOK_HEREDOC`, or `TOK_APPEND`): call `parse_redirection()` which consumes the operator token and the following WORD token, creating a `t_redir` entry and pushing it onto the command's `redirs` vec.
- If the current token is `TOK_WORD`: duplicate the token's value string with `ft_strdup` and push the pointer onto the command's `argv` vec.

After the loop, if the command has both empty argv AND empty redirs, it means we have an empty command (which is a syntax error in the context of pipes). Return the node as-is if it has at least one word or one redirection.

`parse_redirection(tokens, pos, cmd)` handles a single redirection. Save the redirect type from the current operator token. Advance past the operator. The next token MUST be a `TOK_WORD` -- if it is not (either another operator, a pipe, or end of tokens), emit a syntax error: `near unexpected token 'TOKEN'` where TOKEN is the actual token's textual representation (or "newline" if at end). If valid, create a `t_redir` struct: set `type` to the saved redirect type, set `target` to `ft_strdup` of the word token's value. For heredoc specifically (`TOK_HEREDOC`): examine the delimiter (target) for quote characters. If the delimiter string contains any `'` or `"` characters, set the `quoted` flag to 1 (meaning heredoc content should NOT be expanded later). Strip the quote characters from the delimiter to get the actual match string. Then call `read_heredoc()` to immediately read the heredoc content at parse time. Push the completed `t_redir` onto the command's `redirs` vec.

`read_heredoc(delimiter, quoted)` reads heredoc content from standard input at parse time. Set up heredoc signal handling (call `setup_signals_heredoc()`). Enter a loop calling `readline("> ")` to read lines. For each line: compare it against the (unquoted) delimiter string. If the line matches the delimiter exactly, stop reading (do not include the delimiter line in the content). If `readline` returns NULL (ctrl-D or EOF), print a warning message (`minishell: warning: here-document delimited by end-of-file (wanted 'DELIM')`) and stop. Concatenate all non-delimiter lines together with newline characters between them into a single `heredoc_content` string. After reading completes, restore interactive signal handling. Check `g_signal`: if it was set (SIGINT during heredoc), return NULL to indicate the heredoc was cancelled. Otherwise return the concatenated content string.

**AST cleanup function:** `free_ast(node)` recursively frees the entire AST tree. For each node: if it is an AST_CMD, iterate through the argv vec freeing each string, then free the argv vec itself. Iterate through the redirs vec, and for each `t_redir`, free the `target` string and the `heredoc_content` string (if not NULL), then free the redirs vec. For AST_PIPE nodes (or any binary node): recursively call `free_ast` on both `left` and `right` children. Finally free the node itself. Handle NULL gracefully at entry (just return).

**Architecture Decisions:**
- Right-leaning pipe tree (`PIPE(CMD(a), PIPE(CMD(b), CMD(c)))`) is chosen because it simplifies the executor: the left child is always a simple command, and the right child is either a command or another pipe that can be recursively executed.
- Heredoc content is read at parse time (not execution time). This matches bash behavior where all heredocs in a line are read before any commands execute. It also simplifies the executor since heredoc content is already available in the AST.
- The parser sets exit status to 2 for all syntax errors, matching bash behavior.

**Testing:**
- `echo hello` produces AST_CMD with argv=["echo", "hello"], empty redirs
- `cat < in > out` produces AST_CMD with argv=["cat"], redirs=[REDIR_IN("in"), REDIR_OUT("out")] in order
- `a | b | c` produces `PIPE(CMD(a), PIPE(CMD(b), CMD(c)))` -- verify tree structure
- `echo hello | cat` produces `PIPE(CMD(echo, hello), CMD(cat))`
- `> file` produces AST_CMD with empty argv, redirs=[REDIR_OUT("file")]
- `< file cat` produces AST_CMD with argv=["cat"], redirs=[REDIR_IN("file")] -- redirect before command word
- `echo >> file` produces AST_CMD with argv=["echo"], redirs=[APPEND("file")]
- `| echo` produces syntax error near `|`, returns NULL, exit status 2
- `echo |` produces syntax error near `newline`, returns NULL, exit status 2
- `echo > ` (redirect at end) produces syntax error near `newline`
- `echo > |` produces syntax error near `|`
- `echo | | cat` produces syntax error near `|` (second pipe)
- `<<EOF` followed by typing `hello`, then `EOF` produces AST_CMD with empty argv, redirs with HEREDOC containing "hello\n" as content
- `<< "EOF"` sets the quoted flag, delimiter stored as `EOF` (quotes stripped)
- Empty token list produces NULL AST (not an error)
- Multiple redirections: `< in > out >> append << here` all stored in the redirs vec in order

**Edge Cases:**
- Redirect target is a quoted string: `> "file name"` -- the quotes are preserved in the target string (expander handles them later)
- Multiple heredocs in one command: `<< A << B` -- both are read in sequence, both stored in redirs vec, the last one will win during execution (but the first still reads its content)
- Heredoc delimiter with quotes: `<< 'EOF'` -- quoted flag set, delimiter becomes `EOF`
- ctrl-C during heredoc input -- cancels heredoc, returns NULL for the AST, exit status set to 130
- ctrl-D during heredoc input -- warning printed, heredoc content collected up to that point
- Empty heredoc (delimiter on first line) -- heredoc_content is empty string or NULL

**Commit:** `feat: implement recursive descent parser with heredoc support`

---

## Task 3: Expander

**Files:**
- Create `srcs/expander/expander.c` -- `expand_ast()` entry point, AST walker, argv expansion loop
- Create `srcs/expander/expand_var.c` -- per-word expansion state machine, variable lookup
- Create `srcs/expander/expand_utils.c` -- word splitting, quote removal, heredoc expansion
- Update root Makefile SRCS to include the three new expander files
- Update `includes/minishell.h` with expander function prototypes

**Logic:**

`expand_ast(ast, shell)` walks the AST recursively. For AST_PIPE nodes, it recursively expands the left and right subtrees. For AST_CMD nodes, it performs three operations: expand all words in argv (with word splitting and empty-word removal), expand all redirect targets (no word splitting), and expand heredoc content for heredocs with unquoted delimiters.

**Per-word expansion (state machine approach):**

Each word from the token/parser is processed character by character. The state machine maintains: a current state (UNQUOTED, SINGLE_QUOTED, or DOUBLE_QUOTED), a result buffer being built, and a `had_quotes` boolean flag (initially false, set to true whenever a quote character is encountered in the input). The `had_quotes` flag is critical for distinguishing between `$UNSET` (expands to nothing, word removed) and `"$UNSET"` (expands to empty string, word kept).

In UNQUOTED state:
- Single-quote `'` character: switch state to SINGLE_QUOTED, set `had_quotes = true`, do NOT copy the quote character to the result buffer.
- Double-quote `"` character: switch state to DOUBLE_QUOTED, set `had_quotes = true`, do NOT copy the quote character.
- Dollar sign `$`: call the variable expansion logic (described below), append the expansion result to the buffer. Mark that this expansion happened in unquoted context (needed for word splitting decision).
- Any other character: copy it directly to the result buffer.

In SINGLE_QUOTED state:
- Single-quote `'` character: switch state back to UNQUOTED, do NOT copy the quote character. Everything between the opening and closing single quotes was copied verbatim.
- Any other character: copy directly to the result buffer. No variable expansion, no special character handling. Everything is literal inside single quotes.

In DOUBLE_QUOTED state:
- Double-quote `"` character: switch state back to UNQUOTED, do NOT copy the quote character.
- Dollar sign `$`: call the variable expansion logic, append result. Mark that this expansion happened in double-quoted context (no word splitting).
- Any other character: copy directly to the result buffer.

**Variable expansion (dollar sign handling):**

When a `$` is encountered (in UNQUOTED or DOUBLE_QUOTED state), examine the character immediately following it:

- `$?` (dollar followed by question mark): replace with the string representation of `shell->exit_status` using `ft_itoa`. Consume both the `$` and `?` from input.
- `$` followed by a letter or underscore (`[a-zA-Z_]`): this starts a variable name. Read the complete name by consuming characters matching `[a-zA-Z0-9_]*` (letters, digits, underscore). Look up the complete name in `shell->env` using `ft_hashmap_get`. If found, insert the variable's value string. If not found (or the hashmap entry is NULL for export-only vars), insert an empty string (effectively nothing).
- `$` followed by a digit (`0-9`): consume the single digit character. Expand to empty string. Positional parameters are not supported in minishell, but the digit must be consumed to match bash behavior (e.g., `$1` becomes empty, not `$` followed by `1`).
- `$` followed by anything else (another `$`, a space, a quote, end of string, or any non-name character): output a literal `$` character. Do not consume the following character (only the `$` itself is consumed).

**Word splitting (unquoted variable expansions only):**

After expanding all variables and removing quotes from a word, if any variable expansion occurred in UNQUOTED context and the expanded value contains whitespace characters (spaces or tabs), the result must be split into multiple argv entries. The splitting rules:

- Split on runs of whitespace (space and tab characters). Consecutive whitespace produces NO empty fragments (unlike splitting with a single delimiter).
- Each non-empty fragment becomes a separate entry in the new argv.
- If the expansion is inside DOUBLE_QUOTED context, NO word splitting occurs -- the entire expanded value (including any whitespace) stays as one argv entry.
- Splitting can produce zero entries (if the expansion was all whitespace) or multiple entries.

To implement this, track for each segment of the result whether it came from an unquoted variable expansion. When assembling the final word(s), only split at whitespace boundaries that originated from unquoted expansions. Whitespace from literal text or quoted expansions is preserved as-is.

**Empty variable handling and word removal:**

After expansion and quote removal, if a word has become empty:
- If `had_quotes` is false (no quote characters were in the original token): remove the word entirely from argv. This handles the case where `$UNSET` (an unset variable without quotes) should vanish.
- If `had_quotes` is true: keep the empty string in argv. This handles `"$UNSET"` and `""` which should produce an empty argument.

**Argv expansion loop:**

For each word in the original argv of an AST_CMD node:
1. Run the state machine expansion on the word to get the expanded, quote-removed string along with metadata (had_quotes flag, word-splitting needed flag).
2. If the result is empty AND `had_quotes` is false, skip this word (do not add to new argv).
3. If there are unquoted variable expansions that require word splitting, split the result and add each fragment as a separate argv entry.
4. Otherwise, add the single expanded string to the new argv.

Replace the old argv vec with the new one. Free the old strings carefully, ensuring each allocated string is freed exactly once.

**Redirect target expansion:**

Apply the same expansion state machine to each redirect target in the redirs vec. However, do NOT perform word splitting on redirect targets. The result must be exactly one word. If expansion produces an empty string for a required filename, that will be handled as an error during execution (ambiguous redirect).

**Heredoc content expansion:**

For each heredoc in the redirs vec, check the `quoted` flag. If the delimiter was NOT quoted (quoted == 0): scan the `heredoc_content` string and expand `$VAR` and `$?` occurrences using the same variable expansion logic. The heredoc content does not undergo word splitting or quote removal -- only variable substitution. If the delimiter WAS quoted (quoted == 1): leave the heredoc_content as-is, performing no expansion at all.

**Architecture Decisions:**
- The state machine approach (tracking UNQUOTED/SINGLE_QUOTED/DOUBLE_QUOTED) is the most natural way to handle bash's quoting rules. Each state has clear, well-defined behavior.
- Word splitting is intentionally limited to unquoted variable expansions. Literal whitespace in the source and double-quoted expansions are never split. This matches POSIX/bash behavior.
- Quote removal happens as an integrated part of the expansion process (quotes are simply not copied to the output buffer), rather than as a separate pass. This is simpler and avoids issues with distinguishing syntax quotes from literal quote characters.
- Heredoc expansion is simpler than word expansion: only `$` substitution, no quote handling, no word splitting.

**Testing:**
- `echo $HOME` expands to the home directory path (e.g., `/Users/yuan`)
- `echo $?` expands to "0" (or current exit status number)
- `echo $NONEXISTENT` -- word removed from argv, echo prints empty line
- `echo "$NONEXISTENT"` -- empty string kept in argv, echo prints empty line
- `echo '$HOME'` -- prints literal `$HOME` (single quotes prevent expansion)
- `echo "hello $USER world"` -- USER expanded inside double quotes, rest preserved
- `echo hello"world"` -- quote removal merges to `helloworld`
- `VAR="a   b   c"; echo $VAR` -- word splitting produces argv ["echo", "a", "b", "c"], prints `a b c`
- `VAR="a   b   c"; echo "$VAR"` -- no word splitting, prints `a   b   c` with original spacing
- `echo $1` -- digit consumed, expands to empty, word removed
- `echo $` -- literal `$` printed
- `echo $?$?` -- two exit status values concatenated (e.g., "00")
- `echo "$HOME"'$HOME'` -- first part expanded, second part literal, merged into one word
- `echo a"b"c'd'e` -- quote removal produces `abcde`
- `echo $HOME/file` -- expands to `/Users/yuan/file` (expansion stops at `/`)
- `echo $HOME""` -- expands HOME, empty quotes set had_quotes, word is kept even if HOME were empty
- Heredoc with unquoted delimiter: `$HOME` in body is expanded
- Heredoc with quoted delimiter (`<< 'EOF'`): `$HOME` in body is NOT expanded

**Edge Cases:**
- `$` at end of word: literal `$`
- `$?` immediately after other text: `exit$?code` becomes `exit0code` (if status is 0)
- Variable name at word boundary with special chars: `$HOME/path`, `$HOME.txt`, `$HOME:value`
- Empty variable in different quote contexts: `$UNSET` vs `"$UNSET"` vs `'$UNSET'`
- Concatenation across quote types: `"$HOME"'literal'"$USER"` -- three parts merged into one word
- Word splitting with tabs: variable containing tabs should split on them
- Multiple consecutive spaces in variable value with unquoted expansion collapse to single separators in the split result
- `$` followed by `$`: first `$` is literal, second starts a new potential expansion

**Commit:** `feat: implement variable expansion with word splitting and quote removal`

---

## Task 4: Executor -- Simple Commands

**Files:**
- Create `srcs/executor/executor.c` -- `execute_ast()` entry point and AST type dispatcher
- Create `srcs/executor/exec_cmd.c` -- single command execution (fork, execve, waitpid)
- Create `srcs/executor/exec_redir.c` -- redirection setup (open, dup2, heredoc pipe)
- Create `srcs/executor/exec_path.c` -- PATH resolution for external commands
- Create `srcs/env/env_utils.c` -- `env_to_array()` for converting hashmap to char** for execve
- Update root Makefile SRCS to include the new executor and env files
- Update `includes/minishell.h` with executor function prototypes

**Logic:**

`execute_ast(ast, shell)` is the top-level execution entry point. If ast is NULL, return 0 (nothing to execute). If ast->type is AST_CMD, call `execute_cmd(ast, shell)`. If ast->type is AST_PIPE, call `execute_pipe(ast, shell)` (implemented in Task 5 -- for now, this case can print a "not implemented" message or be a stub).

`execute_cmd(cmd, shell)` handles execution of a single simple command (AST_CMD node). There are three main cases:

Case 1 -- Empty argv (bare redirections like `> file`): The command has redirections but no command word. Fork a child process. In the child: set up all redirections (which will create/truncate files as side effects), then call `_exit(0)`. In the parent: wait for the child with `waitpid`, capture the exit status. This ensures files are created/truncated without affecting the shell's own file descriptors.

Case 2 -- Builtin command, not in a pipe: If argv[0] matches one of the 7 builtin names AND we are not currently executing inside a pipe (a flag or context parameter indicates this), execute the builtin in the current shell process. Before calling the builtin: save the current STDIN and STDOUT file descriptors by calling `dup(STDIN_FILENO)` and `dup(STDOUT_FILENO)`. Then set up redirections in the current process, which may modify STDIN and STDOUT via `dup2`. Call the builtin function with the argv and shell. After the builtin returns: restore STDIN and STDOUT from the saved file descriptors using `dup2`, then close the saved fds. Set `shell->exit_status` to the builtin's return value.

Case 3 -- External command (or builtin in a pipe): Fork a child process. In the child: call `setup_signals_child()` to restore default signal handlers (SIGINT and SIGQUIT to SIG_DFL). Set up all redirections. If redirection setup fails, call `_exit(1)`. If the command is a builtin (running in pipe context), call the builtin function and `_exit` with its return value. Otherwise, resolve the command path (see PATH resolution below), convert the environment hashmap to a `char**` array using `env_to_array()`, and call `execve(path, argv, envp)`. If execve fails, print the appropriate error message and call `_exit(exit_code)` where exit_code depends on the error type. CRITICAL: always use `_exit()` in child processes, never `exit()`, to avoid double-flushing the parent's stdio buffers. In the parent: call `setup_signals_exec()` to ignore SIGINT/SIGQUIT while waiting. Call `waitpid(pid, &status, 0)` to wait for the child. If the child was killed by a signal (checked via `WIFSIGNALED(status)`), set exit_status to `128 + WTERMSIG(status)`. If the child exited normally (checked via `WIFEXITED(status)`), set exit_status to `WEXITSTATUS(status)`. Restore interactive signal handling.

`setup_redirections(redirs)` processes the redirections vec left to right, applying each one in sequence:

- REDIR_IN (`<`): Open the target file with `open(target, O_RDONLY)`. If `open` fails, print an error message including the filename and `strerror(errno)`, and return -1 to indicate failure. On success, call `dup2(fd, STDIN_FILENO)` to redirect stdin, then close the opened fd.
- REDIR_OUT (`>`): Open the target file with `open(target, O_WRONLY | O_CREAT | O_TRUNC, 0644)`. If fails, print error and return -1. On success, `dup2(fd, STDOUT_FILENO)`, close fd. This creates the file if it does not exist and truncates it if it does.
- APPEND (`>>`): Open the target file with `open(target, O_WRONLY | O_CREAT | O_APPEND, 0644)`. If fails, print error and return -1. On success, `dup2(fd, STDOUT_FILENO)`, close fd.
- HEREDOC (`<<`): Create a pipe with `pipe(pipe_fd)`. Write the `heredoc_content` string to the write end (`pipe_fd[1]`) using `write`. Close the write end. Then `dup2(pipe_fd[0], STDIN_FILENO)` to redirect stdin to the read end of the pipe. Close the read end fd.
- Processing left to right means the LAST redirection of the same direction wins (stdin or stdout), but earlier redirections still have side effects (creating/truncating files). For example, `echo hello > f1 > f2` creates both f1 and f2, but f1 ends up empty while f2 gets "hello".

`resolve_path(cmd, env)` determines the full path to an external command:

If the command string contains a `/` character (absolute or relative path): use the path as-is. Check `access(cmd, F_OK)`: if the file does not exist, print `minishell: cmd: No such file or directory` and return exit code 127. If the file exists, check `access(cmd, X_OK)`: if not executable, print `minishell: cmd: Permission denied` and return exit code 126. Otherwise, the path is valid.

If the command does not contain `/`: look up `PATH` from the environment hashmap. If PATH is unset (not in hashmap) or its value is empty, print `minishell: cmd: No such file or directory` and return 127. Split the PATH value by `:` delimiter. For each directory component: construct the full path by joining the directory, a `/`, and the command name. Check `access(full_path, F_OK)`: if the file exists, check `access(full_path, X_OK)`: if executable, this is the resolved path -- return it. If the file exists but is not executable, remember this path for a potential "Permission denied" error (but continue searching other PATH directories). After exhausting all PATH directories: if a non-executable match was found, print `minishell: cmd: Permission denied` and return 126. If no match was found at all, print `minishell: cmd: command not found` and return 127.

`env_to_array(env_hashmap)` converts the hashmap back to a NULL-terminated `char**` array suitable for passing to `execve`. Iterate over all entries in the hashmap. For each entry where the value is NOT NULL (skip export-only vars with NULL values): construct a string in `KEY=value` format using string concatenation (`ft_strjoin` or equivalent). Add the string pointer to a dynamically growing array. Terminate the array with a NULL pointer. The caller is responsible for freeing the array and all its strings after `execve` (which only matters if `execve` fails, since on success the process is replaced).

**Redirection fd flow for `echo hello > file1 > file2`:**
```
  Process redirections left to right:

  Step 1: > file1                    Step 2: > file2
  ┌──────────────┐                   ┌──────────────┐
  │ open(file1)  │→ fd=3             │ open(file2)  │→ fd=4
  │ dup2(3, 1)   │  stdout→file1     │ dup2(4, 1)   │  stdout→file2
  │ close(3)     │                   │ close(4)     │
  └──────────────┘                   └──────────────┘

  Result: file1 created (empty), stdout points to file2
  "hello" is written to file2 only
```

**Architecture Decisions:**
- Builtins in the main process (not in pipes) execute without forking to allow them to modify shell state (e.g., `cd` changes directory, `export` modifies environment). The fd save/restore pattern ensures redirections are temporary.
- Builtins inside pipes MUST fork because they run in a subshell context. Changes made (like `export`) should not affect the parent shell.
- Redirections are processed left-to-right matching bash behavior. This ordering matters for cases with multiple redirections of the same type.
- Using `_exit()` instead of `exit()` in child processes is critical to prevent double-flushing of stdio buffers, which could cause duplicate output.
- PATH resolution follows POSIX conventions: `/` in command means direct path, otherwise search PATH directories in order.

**Testing:**
- `ls` lists files (external command resolved via PATH)
- `/bin/ls` works with absolute path
- `./minishell` runs with relative path (contains `/`)
- `./nonexistent` prints "No such file or directory", exit code 127
- `nonexistent_cmd` prints "command not found", exit code 127
- Attempt to execute `/etc/passwd` (exists but not executable) prints "Permission denied", exit code 126
- `echo hello > /tmp/test_out` creates the file with content "hello\n"
- `cat < /tmp/test_out` prints "hello"
- `echo append >> /tmp/test_out` appends to the file
- `> /tmp/empty_file` creates an empty file (bare redirection)
- `echo hello > f1 > f2` creates both files, f1 is empty, f2 has "hello"
- Heredoc: `cat << EOF` followed by `hello` then `EOF` prints "hello"
- `< nonexistent_file cat` prints "No such file or directory" error, exit code 1
- `false; echo $?` in sequence prints "1" (verify exit status propagation -- though minishell has no `;`, test by running `false` then `echo $?` on separate prompt lines)
- `env` output is correct (all KEY=value pairs, no export-only vars)

**Edge Cases:**
- Fork failure (unlikely but possible): print error message, return exit status 1
- Execve failure with various errno values: handle ENOENT, EACCES, etc. appropriately
- Heredoc with empty content (delimiter immediately): write nothing to pipe, stdin reads EOF
- Multiple heredocs on one command: each creates its own pipe, last one wins for stdin
- File permission errors on open: `echo hello > /no/such/dir/file` fails gracefully
- Very long PATH with many directories: iterate all of them
- Redirection error stops command execution: if any redirection fails, do not execute the command

**Commit:** `feat: implement command execution with redirections and PATH resolution`

---

## Task 5: Executor -- Pipes

**Files:**
- Modify `srcs/executor/executor.c` -- add `execute_pipe()` function
- May need `srcs/executor/exec_pipe.c` if `executor.c` would exceed the 5-function-per-file norm limit
- Update root Makefile SRCS if a new file is added
- Update `includes/minishell.h` if new functions are exposed

**Logic:**

`execute_pipe(ast, shell)` executes a pipeline represented by the AST. The AST for `a | b | c` is structured as `PIPE(CMD(a), PIPE(CMD(b), CMD(c)))` (right-leaning tree). The execution is recursive.

Step 1: Create a pipe using `pipe(pipe_fd)`, producing `pipe_fd[0]` (read end) and `pipe_fd[1]` (write end).

Step 2: Fork the left child process. In the left child:
- Close `pipe_fd[0]` (the read end -- this child writes, does not read).
- Redirect stdout to the pipe's write end: `dup2(pipe_fd[1], STDOUT_FILENO)`.
- Close `pipe_fd[1]` (the original fd is no longer needed after dup2).
- Call `setup_signals_child()` to restore default signal handlers.
- Recursively call `execute_ast(ast->left, shell)` to execute the left side of the pipeline. The left side is typically an AST_CMD but could in theory be nested.
- Call `_exit(shell->exit_status)` to exit the child with the command's exit status.

Step 3: Fork the right child process. In the right child:
- Close `pipe_fd[1]` (the write end -- this child reads, does not write).
- Redirect stdin to the pipe's read end: `dup2(pipe_fd[0], STDIN_FILENO)`.
- Close `pipe_fd[0]`.
- Call `setup_signals_child()`.
- Recursively call `execute_ast(ast->right, shell)` to execute the right side. If the right side is another AST_PIPE node, the recursive call will create another pipe and fork again, naturally handling chains of arbitrary length.
- Call `_exit(shell->exit_status)`.

Step 4: In the parent process:
- Close BOTH pipe file descriptors (`pipe_fd[0]` and `pipe_fd[1]`). This is critical -- if the parent keeps the write end open, the right child will never receive EOF on its stdin and will hang.
- Call `setup_signals_exec()` to ignore SIGINT and SIGQUIT while waiting for children.
- Call `waitpid` for BOTH children (order of waiting does not matter, but both must be waited for to avoid zombie processes). Store both pids from the fork calls and wait for each.
- The exit status of the entire pipeline is the exit status of the LAST (rightmost) command. Since the right child is waited for last (or its status is used regardless of wait order), capture its exit status. If the child was killed by a signal, compute `128 + signal_number`. If it exited normally, use `WEXITSTATUS`.
- Restore interactive signal handling.

**Important implementation details:**
- Both sides of the pipe MUST be forked, even if a side contains a builtin. This is because builtins in pipes run in a subshell context. For example, `export X=y | cat` must NOT modify the parent shell's environment. By always forking, builtins in pipes naturally get subshell behavior.
- All pipe fds must be closed in all processes (parent, left child, right child) that do not use them. Failure to close unused fds causes hangs due to the pipe never reaching EOF.
- The recursive structure naturally handles pipe chains of any length. For a 5-command pipeline `a | b | c | d | e`, the tree is `PIPE(a, PIPE(b, PIPE(c, PIPE(d, e))))`. The execution creates a pipe and forks: left child runs `a`, right child recursively handles `PIPE(b, PIPE(c, PIPE(d, e)))`, which creates another pipe and forks, and so on.
- Each forked child must call `_exit()` after executing, never `exit()`.

**Pipe fd wiring for `a | b | c`:**
```
  Parent creates pipe1, forks left+right children:

          pipe1                 pipe2
      ┌────┴────┐           ┌────┴────┐
      w[1]    r[0]          w[1]    r[0]
      │         │           │        │
  ┌───▼───┐ ┌──▼────────────▼──┐ ┌───▼───┐
  │child 1│ │    child 2       │ │child 3│
  │ cmd a │ │     cmd b        │ │ cmd c │
  │       │ │                  │ │       │
  │stdout │ │stdin      stdout │ │stdin  │
  │=w[1]  │ │=r[0]     =w[1]   │ │=r[0]  │
  └───────┘ └──────────────────┘ └───────┘

  Parent closes ALL pipe fds → waitpid all → exit_status = child 3
  Each child closes UNUSED pipe ends before exec
```

**Architecture Decisions:**
- Forking both sides (rather than running one side in the parent) avoids complications with file descriptor management and ensures clean subshell semantics for builtins.
- Recursive execution on the right subtree elegantly handles arbitrary pipeline lengths without explicit loop-based pipe management.
- Waiting for both children prevents zombie processes. The exit status of the pipeline is that of the rightmost command, matching POSIX/bash behavior.

**Testing:**
- `echo hello | cat` prints "hello"
- `echo hello | cat | cat` prints "hello" (3-stage pipeline)
- `echo hello | cat | cat | cat | cat` prints "hello" (5-stage pipeline, stress test)
- `ls | grep Makefile` shows Makefile in output
- `cat /etc/passwd | head -3` prints the first 3 lines of /etc/passwd
- `echo hello | cat -e` prints "hello$" (cat -e shows line endings)
- `export X=before; export X=after | cat; echo $X` prints "before" (export in pipe runs in subshell, does not affect parent)
- `false | true; echo $?` -- run `false | true` then `echo $?`, prints "0" (exit status is last command in pipeline)
- `true | false; echo $?` -- prints "1" (last command failed)
- `echo hello | cat > /tmp/pipe_test; cat /tmp/pipe_test` -- run first command, then verify file contents is "hello"
- `cat /dev/urandom | head -c 10 | wc -c` prints "10" (binary data through pipe)
- Verify no zombie processes after pipe execution (check with `ps` or wait for all children)
- Verify no file descriptor leaks after running many piped commands in sequence

**Edge Cases:**
- Pipe failure (unlikely): `pipe()` returns -1 -- print error, return 1
- Fork failure: print error, close pipe fds, return 1
- SIGPIPE: left child may receive SIGPIPE if right child exits early. This is normal behavior (e.g., `yes | head -1` -- `yes` gets SIGPIPE when `head` closes the pipe).
- Very long pipeline chains: verify no fd leaks by running many commands
- Empty command in pipe: `| cat` should have been caught by parser, but verify graceful handling

**Commit:** `feat: implement pipe execution`

---

## Task 6: Builtins

**Files:**
- Create `srcs/builtins/builtin_echo.c`
- Create `srcs/builtins/builtin_cd.c`
- Create `srcs/builtins/builtin_pwd.c`
- Create `srcs/builtins/builtin_export.c`
- Create `srcs/builtins/builtin_unset.c`
- Create `srcs/builtins/builtin_env.c`
- Create `srcs/builtins/builtin_exit.c`
- Create `srcs/builtins/builtin_utils.c` -- shared helpers (identifier validation, is_builtin check)
- Update root Makefile SRCS to include all new builtin files
- Update `includes/minishell.h` with all builtin function prototypes

All builtins share the same function signature: `int builtin_NAME(char **argv, t_shell *shell)` where `argv` is a NULL-terminated array with `argv[0]` being the command name itself. The return value is the exit status (0 for success, non-zero for errors).

**echo [-n] [args...]:**

Parse leading flags starting from `argv[1]`. An argument is a valid `-n` flag if and only if it consists of a dash `-` followed by one or more `n` characters and nothing else. So `-n` is valid, `-nnn` is valid, `-nnnnn` is valid, but `-nnna` is NOT valid (contains a non-`n` character), `-` alone is NOT valid, and `--n` is NOT valid. Check each argument sequentially: as long as each successive argument matches the `-n+` pattern, it is consumed as a flag. The first argument that does NOT match this pattern stops flag parsing, and that argument and all subsequent arguments are treated as output arguments (even if later arguments look like flags).

If at least one valid `-n` flag was found, set a `no_newline` flag. Print all remaining (non-flag) arguments separated by a single space character. After all arguments are printed, if `no_newline` is false, print a trailing newline `\n`. If true, suppress the trailing newline. Always return 0.

**cd [path]:**

If no argument is provided (argv[1] is NULL): look up `HOME` in the environment hashmap. If `HOME` is not set (not found or NULL value), print `minishell: cd: HOME not set` to stderr and return 1. Use the HOME value as the target path.

If the argument is `-` (argv[1] is the string "-"): look up `OLDPWD` in the environment hashmap. If `OLDPWD` is not set, print `minishell: cd: OLDPWD not set` to stderr and return 1. Use the OLDPWD value as the target path. Additionally, print the new target directory path to stdout (bash behavior for `cd -`).

Before changing directory: save the current working directory by calling `getcwd(NULL, 0)` (or with a sufficiently large buffer). This saved value will become the new OLDPWD.

Call `chdir(target_path)`. If `chdir` fails: print `minishell: cd: TARGET: STRERROR` to stderr, where TARGET is the actual path that was passed to chdir (not a generic message) and STRERROR is the result of `strerror(errno)`. Free the saved previous directory if it was allocated. Return 1.

On success: update `OLDPWD` in the environment hashmap to the saved previous directory (using `ft_hashmap_set`). Update `PWD` in the environment hashmap to the new current directory (calling `getcwd` again to get the canonical path). Return 0.

**pwd:**

Call `getcwd(NULL, 0)` to get the current working directory as a dynamically allocated string. Print the result followed by a newline to stdout. Free the buffer. Return 0. If `getcwd` fails for any reason (extremely unlikely), print an error and return 1.

**export [name[=value]...]:**

No arguments (argv[1] is NULL): display all exported variables in sorted alphabetical order. Collect all keys from the hashmap into a temporary array (using `ft_hashmap_iter` or similar iteration). Sort the array alphabetically using a simple comparison-based sort (e.g., selection sort or insertion sort -- efficiency is not critical for a small array). For each key in sorted order: if the entry has a non-NULL value, print `declare -x KEY="value"\n`. If the entry has a NULL value (export-only), print `declare -x KEY\n` (no `="..."` part). Free the temporary array. Return 0.

With arguments: iterate through each argument starting from argv[1]. For each argument:

First, determine the name portion. If the argument contains an `=` character, the name is everything before the first `=` (split at first `=` only, so `VAR=val=ue` has name `VAR` and value `val=ue`). If no `=`, the entire argument is the name.

Validate the name using `is_valid_identifier(name)`: the name must match the pattern `[a-zA-Z_][a-zA-Z0-9_]*`. The first character must be a letter or underscore. Subsequent characters must be letters, digits, or underscore. An empty name is invalid. If the name is invalid, print `minishell: export: 'FULLARG': not a valid identifier` to stderr (include the full original argument, not just the name portion), set the return value to 1, and continue to the next argument (do not stop processing).

If the argument contains `=`: extract the value (everything after the first `=`), duplicate it with `ft_strdup`, and store it in the hashmap with `ft_hashmap_set(shell->env, name, value)`. The hashmap's del callback will free any previously stored value for that key.

If the argument does NOT contain `=`: this is an export-only declaration. Check if the key already exists in the hashmap with a non-NULL value: if so, do nothing (do not overwrite an existing value with NULL). If the key does not exist or has a NULL value, set it in the hashmap with NULL as the value.

Return 0 if all arguments were valid, or 1 if any argument had an invalid identifier.

**unset [name...]:**

For each name in the arguments (starting from argv[1]): call `ft_hashmap_del(shell->env, name)` to remove the entry from the environment. If the key does not exist, the delete operation silently does nothing (this is not an error). Unlike export, unset does NOT validate identifier names in standard bash behavior. Always return 0.

**env:**

Iterate over all entries in the environment hashmap. For each entry where the value is NOT NULL (skip export-only variables that have NULL values): print the entry as `KEY=value\n` to stdout. Return 0. The order of output does not need to be sorted (unlike export display).

**exit [n]:**

Always print `exit\n` to stderr as the first action (even before validating arguments -- this matches bash behavior).

No arguments (argv[1] is NULL): set `shell->running = 0` to signal the main loop to exit. Return the current `shell->exit_status` (the shell exits with whatever the last command's status was).

One argument (argv[1] is not NULL, argv[2] is NULL): check if the argument is a valid number. A valid number consists of optional leading whitespace, an optional `+` or `-` sign, followed by one or more digits, followed by optional trailing whitespace. No other characters are allowed. If the argument is not a valid number: print `minishell: exit: ARG: numeric argument required` to stderr, set `shell->running = 0`, and return 2 (some implementations return 255 -- 2 matches common bash behavior). If valid: parse the number, compute `n % 256` (handling negative numbers correctly: `-1 % 256` should produce 255, since exit codes are unsigned bytes). Set `shell->running = 0` and return the computed value.

Two or more arguments (argv[2] is not NULL): if the first argument is not numeric, print the "numeric argument required" error, set `shell->running = 0`, return 2. If the first argument IS numeric, print `minishell: exit: too many arguments` to stderr, do NOT set `shell->running = 0` (the shell continues running), and return 1.

**Builtin dispatch (is_builtin and execution routing):**

`is_builtin(cmd)` checks the command name against the 7 builtin names (`echo`, `cd`, `pwd`, `export`, `unset`, `env`, `exit`) using `ft_strcmp` (or equivalent string comparison). Returns 1 if the command is a builtin, 0 otherwise. This function goes in `builtin_utils.c`.

`is_valid_identifier(name)` validates a string as a valid shell variable identifier. Returns 1 if valid (`[a-zA-Z_][a-zA-Z0-9_]*`), 0 otherwise. An empty string or NULL is invalid. This function also goes in `builtin_utils.c` since both export and potentially other modules use it.

In `execute_cmd` (from Task 4), after determining that argv[0] is a builtin, dispatch to the correct function using a series of if/else-if comparisons: if `ft_strcmp(argv[0], "echo") == 0`, call `builtin_echo`. Else if `cd`, call `builtin_cd`. And so on for all 7 builtins.

**Architecture Decisions:**
- Each builtin is in its own file to maintain clear separation and stay within the 5-function-per-file norm limit.
- The shared `is_valid_identifier` helper avoids code duplication between export and any future validation needs.
- Builtins receive the full argv (including argv[0] as the command name) to match the convention used by `main(argc, argv)` and `execve`.
- `exit` printing "exit" to stderr before validation matches bash's behavior and is important for interactive mode feedback.

**Testing:**
- `echo hello world` prints "hello world\n"
- `echo -n hello` prints "hello" with no trailing newline
- `echo -nnn hello` prints "hello" with no newline (`-nnn` is valid)
- `echo -nnna hello` prints "-nnna hello\n" (`-nnna` is not a valid flag)
- `echo -n -n -n hello` prints "hello" with no newline (multiple valid `-n` flags)
- `echo` with no arguments prints just a newline
- `cd /tmp` then `pwd` prints "/tmp"
- `cd /nonexistent` prints "minishell: cd: /nonexistent: No such file or directory"
- `cd` with HOME unset prints "minishell: cd: HOME not set"
- `cd -` prints the previous directory path and changes to it
- `cd -` with OLDPWD unset prints "minishell: cd: OLDPWD not set"
- `pwd` prints the current working directory path
- `export` with no args shows all variables sorted, format: `declare -x NAME="value"`
- `export FOO=bar` then `echo $FOO` prints "bar"
- `export FOO` (no =) shows `declare -x FOO` in export output, does NOT show in `env`
- `export 1INVALID=x` prints "not a valid identifier" error
- `export =value` prints "not a valid identifier" error
- `export ""` prints "not a valid identifier" error
- `export A=1 2BAD B=2` -- A is set, 2BAD prints error, B is set, return status 1
- `unset FOO` removes FOO from environment
- `unset NONEXISTENT` silently succeeds
- `env` shows all variables with values (KEY=value format), excludes export-only vars
- `exit` prints "exit" and exits shell with current status
- `exit 42` prints "exit" and exits with status 42
- `exit abc` prints "exit", "numeric argument required" error, exits with status 2
- `exit 1 2` prints "exit", "too many arguments", does NOT exit (shell continues), status 1
- `exit -1` exits with status 255 (unsigned byte: 256 - 1)
- `exit 256` exits with status 0 (256 % 256)
- `exit "  42  "` valid, exits with status 42 (whitespace trimmed)
- `exit +42` valid, exits with status 42

**Edge Cases:**
- `echo -n` alone: prints nothing (no args, newline suppressed) -- empty output
- `cd` followed by `cd -` twice: should alternate between two directories
- `export` display with special characters in values: quotes in values should be shown as-is
- `exit` in a pipe: `exit | cat` -- runs in subshell, does NOT exit the parent shell
- `export VAR=` (equals with empty value): stores empty string as value, shows as `declare -x VAR=""`
- Identifier validation edge cases: `_` alone is valid, `_1abc` is valid, empty string is invalid

**Commit:** `feat: implement all 7 builtins`

---

## Task 7: Main Loop Integration

**Files:**
- Modify `srcs/main.c` -- integrate the full lexer, parser, expander, executor pipeline into the main REPL loop
- May need minor adjustments to `includes/minishell.h` to ensure all prototypes are present

**Logic:**

Update the main loop in `main.c` to process each input line through the complete 4-phase pipeline. The loop body becomes:

1. Set up interactive signal handling: call `setup_signals_interactive()` at the beginning of each iteration to ensure signals are configured for the readline prompt.

2. Read input: call `readline("minishell$ ")` to display the prompt and read a line. Store the result in a `char *line` variable.

3. Handle NULL (ctrl-D / EOF): if readline returns NULL, print "exit\n" to stderr and break out of the loop. This ends the shell session.

4. Add to history: if the line is non-empty (not a zero-length string), call `add_history(line)` to add it to the readline history.

5. Check signal flag: after readline returns, check if `g_signal` was set during the readline call (SIGINT received). If `g_signal` is non-zero: set `shell.exit_status = 130` (standard SIGINT exit code), reset `g_signal = 0`. The readline library may have already handled the display (new prompt), but since we are not calling rl_on_new_line/rl_replace_line in the signal handler, we may need to call them here if the line was interrupted. If the line is empty and g_signal was set, free the line and continue to the next iteration.

6. Tokenize (Lexer phase): call `tokenize(line)` to produce a `t_vec` of tokens. If `tokenize` returns NULL, an unclosed quote was detected. Set `shell.exit_status = 2`, free the line, and continue to the next iteration (the tokenizer already printed the error message).

7. Check for empty input: if the token vec is empty (no tokens produced -- empty line or whitespace-only), free the token vec, free the line, and continue. This is not an error.

8. Parse (Parser phase): call `parse(tokens, &shell)` to build the AST from the token list. After `parse` returns, free the tokens (the parser has consumed what it needs, copying values into the AST). If `parse` returns NULL, a syntax error occurred. The exit status was already set to 2 by the parser, and the error message was printed. Free the line and continue.

9. Expand (Expander phase): call `expand_ast(ast, &shell)` to perform variable expansion, word splitting, and quote removal on all words in the AST. This modifies the AST in place.

10. Execute (Executor phase): call `execute_ast(ast, &shell)` to execute the command tree. This sets `shell.exit_status` to the result of the executed command(s).

11. Cleanup: call `free_ast(ast)` to free the entire AST tree and all its contents. Call `free(line)` to free the readline-allocated line.

12. Check running flag: the while loop condition checks `shell.running`. If `builtin_exit` set `running` to 0 during execution, the loop terminates.

After the loop ends: free the environment hashmap with `ft_hashmap_free(shell.env)`. Call `rl_clear_history()` to clean up readline's history. Return `shell.exit_status` as the program's exit code.

**Signal integration details:**

The interaction between signals and readline requires careful handling. When SIGINT arrives during readline:
- The signal handler sets `g_signal` and writes a newline.
- readline is interrupted (because SA_RESTART is not set for SIGINT).
- readline may return the partially typed line, an empty string, or NULL depending on the implementation.
- After readline returns, the main loop checks `g_signal`, sets exit_status to 130, and handles the display.

For signal handling after readline returns but before processing the line: this is the safe place to call readline display functions like `rl_on_new_line()` and `rl_replace_line("", 0)` since these are not async-signal-safe and must not be called from signal handlers.

**Architecture Decisions:**
- The pipeline is strictly sequential: tokenize, then parse, then expand, then execute. Each phase fully completes before the next begins.
- Error handling at each phase causes the pipeline to short-circuit: if tokenizing fails, we skip all subsequent phases. If parsing fails, we skip expansion and execution. This keeps the logic simple and prevents operating on invalid data.
- Token cleanup happens after parsing (not after execution) because the parser copies what it needs into the AST. The AST then owns all the data and is freed after execution.
- The `running` flag is only set to 0 by `builtin_exit`. All other exit paths (ctrl-D) use `break` to exit the loop.

**Testing:**
- Full pipeline: `echo hello` prints "hello"
- `echo $HOME` prints the home directory path
- `ls | grep Makefile` shows Makefile in output
- `echo hello > /tmp/integration_test` then `cat /tmp/integration_test` shows "hello"
- `cat << EOF` followed by `hello` and `EOF` prints "hello"
- Empty line: just pressing Enter shows a new prompt, no errors
- Whitespace-only input: shows a new prompt, no errors
- Unclosed quote: `echo "hello` shows syntax error, next prompt works normally
- `|` alone: syntax error, exit status 2
- `echo $?` after a syntax error: prints "2"
- ctrl-C during readline: new prompt appears, `echo $?` prints "130"
- ctrl-D at empty prompt: "exit" printed, shell exits
- `exit` from command: "exit" printed, shell exits
- Multiple commands in sequence: `echo hello`, `echo world`, `echo $?` -- each works correctly, exit status propagates
- `false` then `echo $?` prints "1", then `echo $?` prints "0" (echo succeeded)

**Edge Cases:**
- Extremely long input lines: handled by readline's dynamic allocation
- Rapid ctrl-C presses: g_signal is set atomically, no race conditions
- Running `exit` inside a pipe: `exit | cat` -- exit runs in subshell, shell continues
- Memory leaks: verify all paths (success, error at each phase) clean up properly

**Commit:** `feat: integrate full pipeline in main loop`

---

## Task 8: Signal Handling Polish

**Files:**
- Modify `srcs/signals/signals.c` -- add execution mode and heredoc mode signal handlers
- May need `srcs/signals/signal_utils.c` if the file would exceed 5 functions per file (norm limit)
- Update root Makefile SRCS if a new file is added
- Update `includes/minishell.h` with any new signal function prototypes

**Logic:**

Implement four distinct signal handling modes, each with its own setup function. The shell switches between these modes depending on its current state (waiting for input, executing a child, reading heredoc).

**`setup_signals_interactive()` -- Active during readline prompt:**

Configure SIGINT with a handler function that performs exactly two operations: set `g_signal = sig` and call `write(1, "\n", 1)`. Both of these are async-signal-safe. The handler must NOT call `rl_on_new_line()`, `rl_replace_line()`, or `rl_redisplay()` because these readline functions are NOT async-signal-safe and can cause undefined behavior or deadlocks if called from a signal handler. Configure SIGQUIT with `SIG_IGN` (pressing ctrl-\ at the prompt does nothing).

Use `sigaction()` for both signals. When setting up the `struct sigaction`, zero out the entire struct first (with `memset` or `ft_memset`). Set `sa_handler` to the handler function (or `SIG_IGN`). Call `sigemptyset(&sa.sa_mask)` to initialize the signal mask. Do NOT set the `SA_RESTART` flag -- this is important because when `SA_RESTART` is absent, readline's underlying `read()` call will be interrupted by SIGINT and readline will return, allowing the main loop to detect the signal and refresh the prompt.

After readline returns in the main loop, check `g_signal`. If it is set: set exit_status to 130, reset g_signal to 0. At this point (outside the signal handler, in normal code flow), it is safe to call `rl_on_new_line()` and `rl_replace_line("", 0)` to reset readline's internal state for the next prompt.

**`setup_signals_exec()` -- Active in parent while a child process is running:**

Configure SIGINT with `SIG_IGN`. Configure SIGQUIT with `SIG_IGN`. This means the parent process ignores both signals while a child is executing. The child process will handle the signals with its own (default) handlers.

After `waitpid` returns, check how the child terminated. If `WIFSIGNALED(status)` is true (child killed by a signal): if `WTERMSIG(status)` is SIGINT, write `"\n"` to stderr (to move past the `^C` that the terminal echoed). If `WTERMSIG(status)` is SIGQUIT, write `"Quit (core dumped)\n"` to stderr (matching bash's output for SIGQUIT). Set the shell's exit_status to `128 + WTERMSIG(status)`.

After processing the child's status, call `setup_signals_interactive()` to restore interactive signal handling for the next prompt.

**`setup_signals_child()` -- Set in forked child before execve:**

Configure SIGINT with `SIG_DFL` (default action -- terminate). Configure SIGQUIT with `SIG_DFL` (default action -- terminate with core dump). This restores normal signal behavior for the child process, so that signals sent to the child (e.g., ctrl-C sends SIGINT to the foreground process group) cause the child to terminate as expected.

This function is called in the child process immediately after `fork()`, before setting up redirections or calling `execve`.

**`setup_signals_heredoc()` -- Active during heredoc input reading:**

Configure SIGINT with a SEPARATE handler function (not the same as the interactive handler). This heredoc SIGINT handler performs three operations: set `g_signal = sig`, call `write(1, "\n", 1)`, and call `close(STDIN_FILENO)`. Closing stdin forces the `readline("> ")` call in the heredoc reading loop to return NULL, which breaks the loop. This is necessary because the heredoc reading happens in the main process (not a child), so we cannot simply kill the process.

Configure SIGQUIT with `SIG_IGN` (ctrl-\ does nothing during heredoc input).

After the heredoc reading loop finishes (either normally by finding the delimiter, or abnormally due to SIGINT or EOF), restore the appropriate signal mode. If returning to the main prompt, call `setup_signals_interactive()`. Check `g_signal`: if it was set (SIGINT during heredoc), the heredoc content should be discarded, the AST construction should be aborted, and exit_status should be set to 130.

**STDIN save/restore pattern for heredoc:**
Before entering the heredoc reading loop, save STDIN: `saved_stdin = dup(STDIN_FILENO)`. After the reading loop completes (whether normally by finding the delimiter, abnormally by SIGINT, or by EOF/ctrl-D), restore STDIN: `dup2(saved_stdin, STDIN_FILENO)` then `close(saved_stdin)`. This is critical — without restoration, readline will fail because STDIN is closed. This pattern is the same as the fd save/restore used for builtin redirections.

**General implementation requirements:**
- Always use `sigaction()`, never `signal()`. `sigaction` provides well-defined behavior across platforms, while `signal` has implementation-defined behavior for handler persistence and interrupted system calls.
- Always zero out the `struct sigaction` before use to avoid uninitialized field issues.
- Always call `sigemptyset()` on `sa_mask` to start with an empty signal mask.
- The ONLY data accessed by signal handlers is the global `g_signal` variable (type `volatile sig_atomic_t`) and the functions `write()` and `close()`, all of which are async-signal-safe per POSIX.

**Architecture Decisions:**
- Four distinct signal modes provide clean separation of concerns. Each mode knows exactly what signals should do in its context.
- Not calling readline functions from signal handlers is a deliberate safety measure. Many minishell implementations get this wrong and experience intermittent crashes or hangs.
- Closing STDIN in the heredoc signal handler is a technique to break out of readline without using longjmp or other non-portable mechanisms.
- Ignoring signals in the parent during child execution ensures that signals are delivered to the child (which is in the same process group) and not to the parent.

**Testing:**
- Interactive mode: ctrl-C at empty prompt shows `^C` (from terminal echo) and a new prompt on the next line. `echo $?` after ctrl-C prints "130".
- Interactive mode: ctrl-\ at prompt does nothing (no output, prompt stays).
- During external command execution (e.g., `cat` with no arguments, waiting for input): ctrl-C sends SIGINT to cat, cat terminates, shell shows new prompt. `echo $?` prints "130".
- During external command execution: ctrl-\ sends SIGQUIT to the process. Output shows `^\Quit (core dumped)` and new prompt. `echo $?` prints "131".
- During `sleep 10`: ctrl-C interrupts sleep, shell returns promptly with exit code 130.
- During heredoc input (`<< EOF`): ctrl-C cancels the heredoc, shows new prompt. `echo $?` prints "130". The shell continues to function normally (stdin is restored).
- During heredoc input: ctrl-\ does nothing.
- ctrl-D at empty prompt: "exit" is printed to stderr, shell exits.
- ctrl-D during heredoc input: warning about delimiter printed, heredoc ends with collected content.
- After signal handling, subsequent commands work correctly (signal handlers properly restored).
- Multiple ctrl-C presses in rapid succession: shell handles them gracefully without crashing.
- `cat | cat | cat` then ctrl-C: all processes in the pipeline terminate, shell shows new prompt.

**Edge Cases:**
- SIGINT received exactly as readline is about to return: g_signal is set, main loop detects it
- SIGINT during pipe execution with multiple children: parent ignores it, all children receive it via process group
- Heredoc SIGINT followed by immediately typing a new command: stdin must be properly restored
- SIGQUIT during heredoc: ignored (no core dump from shell)
- Signal during fork: handle EINTR appropriately

**Commit:** `feat: implement complete signal handling for all modes`

---

## Task 9: Edge Cases and Hardening

**Files:**
- Various modifications across all modules (lexer, parser, expander, executor, builtins) to handle edge cases
- No new files expected; modifications to existing files

**Logic:**

Systematically review each module and verify or fix handling of edge cases. This task involves careful testing and targeted fixes rather than new feature development.

**Lexer edge cases:**
- Input that is only whitespace (spaces and tabs): should return an empty token vec (not NULL). Verify the tokenizer does not produce spurious tokens.
- Multiple consecutive operators like `>>|` should tokenize as APPEND + PIPE. `>>>` should tokenize as APPEND + REDIR_OUT. `<<<` should tokenize as HEREDOC + REDIR_IN. The lexer greedily matches 2-char operators first, then single-char.
- Very long input lines: ensure no buffer overflows. All buffers should be dynamically allocated and grown as needed. Do not use fixed-size char arrays.
- Special characters that are NOT metacharacters: `@`, `#`, `!`, `%`, `^`, `&`, `*`, `(`, `)`, `{`, `}`, `[`, `]`, `;`, `:`, `,`, `.`, `?`, `~`, `+`, `=`, and backslash `\` are all treated as regular word characters by the lexer (they are not operators or delimiters in minishell mandatory part).
- Null bytes in input: unlikely from readline but handle gracefully if encountered.

**Parser edge cases:**
- Multiple redirections on a single command: `< in > out >> append << here` -- all four are stored in the redirs vec in the order they appear. Verify the vec grows correctly.
- Redirect before the command word: `< file cat` -- the redirection `< file` appears first in the token list, then the word `cat`. The parser should correctly add the redirect to the redirs vec and `cat` to argv. Result: argv=["cat"], redirs=[REDIR_IN("file")].
- Only redirections, no command word: `> file` -- valid, produces an AST_CMD with empty argv and one redirection. This should create/truncate the file during execution.
- Multiple heredocs on one command: `<< A << B` -- both heredoc contents are read at parse time (first A's content, then B's content). Both are stored in the redirs vec. During execution, both pipes are set up left-to-right, so B's content wins for stdin.
- Redirect operators adjacent to each other: `>><<` tokenizes as APPEND + HEREDOC. The parser then expects a WORD after APPEND, finds HEREDOC (not a WORD), and produces a syntax error.

**Expander edge cases:**
- Empty string as command after expansion: if argv[0] is `""` (empty quotes), after quote removal it becomes an empty string. The executor should recognize this as a command name of "" and print `: command not found` (or `'': command not found`), returning exit code 127.
- Concatenation across quote types: `"$HOME"'literal'"$USER"` -- the expander processes each section according to its quoting context. The double-quoted `$HOME` is expanded. The single-quoted `literal` is kept as-is. The double-quoted `$USER` is expanded. All three sections merge into a single word because there are no unquoted spaces between them.
- Dollar sign at end of word: `hello$` -- the `$` is not followed by a valid variable name character, so it remains literal. Result: `hello$`.
- `$?` embedded in other text: `exit$?code` -- `$?` expands to the exit status (e.g., "0"), surrounding literal text is preserved. Result: `exit0code`.
- Variable name boundary: `$HOME/file` -- the variable name is `HOME` (the `/` is not a valid name character), expansion produces the home directory path, then `/file` is literal. Result: `/Users/yuan/file`.
- `$HOME""` -- HOME is expanded, the empty double-quotes set `had_quotes` to true, so the word is never removed even if HOME were empty.
- `$` followed by `$`: `$$` -- the first `$` sees the second `$` which is not a valid name start character, so the first `$` is literal. Then the second `$` is processed, also literal (if at end of string or followed by non-name char). Result depends on what follows.

**Executor edge cases:**
- Command is empty string `""`: after quote removal, argv[0] is "". The executor should print `minishell: : command not found` and return 127. Do not pass empty string to execve.
- PATH is set to empty string (`export PATH=`): the PATH exists but is empty. An empty PATH means only the current directory is searched. Check if the command exists as `./cmd`.
- PATH contains empty components: `PATH=:/usr/bin` or `PATH=/usr/bin:` or `PATH=/usr/bin::/usr/local/bin`. Empty components (from leading, trailing, or consecutive colons) mean "current directory". When splitting PATH on `:`, treat empty segments as `.`.
- Very long pipe chains: verify no file descriptor leaks. After each pipe execution, all pipe fds should be closed. Run a stress test with many pipes (e.g., 10+ stages) and verify with `lsof` or fd counting.
- Fork failure: `fork()` returns -1. Print an error using `perror` or `strerror(errno)`, return exit status 1. Do not crash.
- Execve failure: handle different errno values appropriately. ENOENT → "No such file or directory" (127). EACCES → "Permission denied" (126). Other errors → print strerror(errno) with exit code 126.
- Directory as command: `./` or `/tmp/` -- execve will fail with "Permission denied" or "Is a directory". Handle gracefully.

**Builtin edge cases:**
- `cd` with too many arguments: bash allows extra args (uses first arg, ignores rest). Follow bash behavior -- use argv[1] as the target, ignore argv[2+].
- `exit` with leading/trailing whitespace in number: `exit "  42  "` -- valid number, exit with 42. The number parsing should trim whitespace.
- `exit` with explicit plus sign: `exit +42` -- valid, exit with 42.
- `exit` with negative number: `exit -42` -- valid, exit with 214 (256 - 42, since `-42 & 0xFF` = 214).
- `exit` with very large numbers: handle overflow. Numbers exceeding long long range should be treated as non-numeric ("numeric argument required").
- `export =value` -- name is empty, which fails `is_valid_identifier`, prints error.
- `export ""` -- name is empty string, fails validation.
- `echo` with no arguments: prints just a newline character.
- `echo ""` -- prints an empty line (the empty argument is included but is empty, followed by newline).

**Memory management hardening:**
- Trace through all code paths (success and error) and verify no memory leaks. Every `malloc`/`ft_strdup`/`ft_strjoin` should have a corresponding `free` on all paths.
- Ensure all file descriptors are closed on error paths. Pipe fds, redirected fds, and saved fds must all be cleaned up.
- `free_ast` must handle partial ASTs where some fields are NULL (e.g., if the parser encounters an error mid-construction).
- Token cleanup must handle partial token lists (e.g., if tokenization fails partway through).
- Verify no double-free scenarios, especially during the expander's argv replacement logic.

**Testing:**

Run the complete integration test suite (from Task 10) plus the following specific edge case tests:

- Stress test: `echo a | echo b | echo c | echo d | echo e` -- verify no fd leaks, all processes terminate
- `""` as a command: prints "command not found", exit 127
- `''` as a command: same as above
- `echo $` prints "$"
- `echo "$"` prints "$"
- `export A="hello   world"; echo $A` prints "hello world" (word splitting collapses whitespace)
- `export A="hello   world"; echo "$A"` prints "hello   world" (original spacing preserved)
- `echo a"b"c'd'e` prints "abcde"
- `> /tmp/exists < /tmp/nonexistent` -- error on nonexistent file, but /tmp/exists was already created (redirections left to right)
- Redirect error prevents command execution: `echo hello > /permission/denied/file` -- error printed, "hello" is NOT written to stdout
- `export FOO=; echo "[$FOO]"` prints "[]" (FOO is set to empty string)
- `unset PATH; ls` -- "No such file or directory" error (PATH unset)
- Multiple heredocs: `cat << A << B` with contents for both -- B's content is used for stdin
- `echo hello | cat > /tmp/pipe_redir` then `cat /tmp/pipe_redir` shows "hello"
- Memory leak check: run many commands in succession and monitor memory usage

**Edge Cases:**
- All of the above are edge cases. The key is systematic verification rather than discovering new requirements.

**Commit:** `fix: handle edge cases across all modules`

---

## Task 10: Integration Testing

**Files:**
- Create `tests/run_tests.sh` -- main integration test runner script
- May create additional helper scripts or test data files in `tests/` directory

**Logic:**

Build a comprehensive test harness that compares minishell output against bash for a large set of test cases. The test runner automates the process of feeding commands to both minishell and bash, capturing their outputs, and reporting differences.

**Test runner design:**

The test runner is a bash script (`tests/run_tests.sh`). For each test case:
1. Define the input command(s) as a string.
2. Run the command through minishell: pipe the command to `./minishell` via `echo "COMMAND" | ./minishell 2>/tmp/ms_stderr`, capturing stdout to a variable and the exit code via `$?`. Redirect stderr to a temp file for comparison.
3. Run the same command through bash: `echo "COMMAND" | bash --posix 2>/tmp/bash_stderr`, capturing stdout and exit code similarly.
4. Compare stdout, stderr, and exit code between minishell and bash.
5. Report PASS if all three match, FAIL if any differ. On failure, show the expected (bash) and actual (minishell) outputs.
6. Track total tests, passed, and failed. Print a summary at the end.

For interactive features that require a tty (like signal handling), the test runner may need to use `expect` or similar tools, or those tests may be marked as manual-verification tests.

**Test categories and specific test cases:**

**Basic commands:**
- `echo hello world` -- expected output: "hello world"
- `echo` with no args -- expected: empty line
- `/bin/ls` -- expected: directory listing (compare against bash output)
- `nonexistent_command` -- expected: error message containing "command not found", exit code 127
- `/bin/echo test` -- expected: "test"

**Quoting:**
- `echo "hello world"` -- "hello world"
- `echo 'hello world'` -- "hello world"
- `echo "hello 'world'"` -- "hello 'world'" (single quotes inside double quotes are literal)
- `echo 'hello "world"'` -- `hello "world"` (double quotes inside single quotes are literal)
- `echo "hello""world"` -- "helloworld" (adjacent double-quoted strings merge)
- `echo "'$HOME'"` -- single quotes around the expanded HOME value (double quotes allow expansion, single quotes are literal characters)
- `echo '"$HOME"'` -- `"$HOME"` (single quotes prevent expansion, double quotes are literal characters)
- `echo "hello"'world'"!"` -- "helloworld!" (three quoted sections merge)

**Variable expansion:**
- `echo $HOME` -- home directory path
- `echo $?` after running `true` -- "0"
- `echo $?` after running `false` -- "1"
- `echo $NONEXISTENT` -- empty line (variable removed, echo prints newline)
- `echo "$NONEXISTENT"` -- empty line (empty string kept, echo prints empty arg + newline)
- `echo $HOME$USER` -- concatenated home path and username
- `echo "$HOME/$USER"` -- home path, slash, username
- `echo $1 $2 $9` -- empty (digits consumed, all expand to nothing)
- `echo hello$` -- "hello$" (literal dollar at end)
- `echo $?$?` -- double exit status (e.g., "00" after success)

**Pipes:**
- `echo hello | cat` -- "hello"
- `echo hello | cat | cat | cat` -- "hello"
- `ls | head -1` -- first file/directory in listing
- `cat /dev/urandom | head -c 10 | wc -c` -- "10"
- `false | true` then `echo $?` -- "0" (exit status of last command)
- `true | false` then `echo $?` -- "1"
- `echo hello | cat -e` -- "hello$" (cat -e shows line endings)

**Redirections:**
- `echo hello > /tmp/ms_test_out` then `cat /tmp/ms_test_out` -- "hello"
- Run `echo hello >> /tmp/ms_test_append` twice, then `cat /tmp/ms_test_append` -- "hello\nhello"
- `cat < /tmp/ms_test_out` -- "hello" (reads from file)
- `< /tmp/nonexistent_file` -- error message, non-zero exit
- `> /tmp/ms_test_empty` then check file exists and is empty
- `echo hello > f1 > f2` -- f1 created but empty, f2 has "hello"
- `echo hello > /tmp/ms_redir` then `echo world >> /tmp/ms_redir` then `cat /tmp/ms_redir` -- "hello\nworld"

**Heredoc:**
- Basic heredoc: `cat << EOF\nhello world\nEOF` -- "hello world"
- Heredoc with variable expansion (unquoted delimiter): `cat << EOF\n$HOME\nEOF` -- expands HOME
- Heredoc with quoted delimiter (no expansion): `cat << 'EOF'\n$HOME\nEOF` -- literal "$HOME"
- Multiple lines in heredoc
- Multiple heredocs on one line (last wins)

**Builtins -- echo:**
- `echo hello world` -- "hello world"
- `echo -n hello` -- "hello" (no newline)
- `echo -nnn hello` -- "hello" (no newline, -nnn valid)
- `echo -nnna hello` -- "-nnna hello" (invalid flag, treated as argument)
- `echo -n -n -n hello` -- "hello" (no newline)
- `echo -n` -- empty (no output at all)

**Builtins -- cd:**
- `cd /tmp` then `pwd` -- "/tmp" (or "/private/tmp" on macOS)
- `cd /nonexistent_path` -- error message
- Test with HOME unset: `unset HOME; cd` -- "HOME not set" error
- `cd -` after changing directories -- prints and changes to previous dir

**Builtins -- pwd:**
- `pwd` -- current directory path

**Builtins -- export:**
- `export` with no args -- sorted list of `declare -x` lines
- `export FOO=bar; echo $FOO` -- "bar"
- `export FOO; export` -- shows `declare -x FOO` (no value)
- `export 1BAD=x` -- "not a valid identifier" error
- `export A=1 B=2; echo $A $B` -- "1 2"

**Builtins -- unset:**
- `export FOO=bar; unset FOO; echo $FOO` -- empty line (FOO removed)

**Builtins -- env:**
- `env` -- all environment variables with values

**Builtins -- exit:**
- `exit` -- exits shell
- `exit 42` -- exits with 42
- `exit abc` -- "numeric argument required" error
- `exit 1 2` -- "too many arguments", shell continues
- `exit -1` -- exits with 255
- `exit 256` -- exits with 0

**Error handling:**
- Unclosed single quote: `echo 'hello` -- syntax error
- Unclosed double quote: `echo "hello` -- syntax error
- Syntax errors: `|`, `> |`, `echo |`, `echo > ` -- appropriate error messages
- Permission denied on executable: find or create a non-executable file, try to run it -- exit 126
- Non-existent path: `./no_such_file` -- exit 127

**Signal tests (may require manual verification):**
- ctrl-C at prompt: new prompt, exit status 130
- ctrl-D at prompt: shell exits
- ctrl-C during `cat`: cat terminates, new prompt
- ctrl-\ during `cat`: "Quit (core dumped)" message

**Architecture Decisions:**
- Using bash --posix as the reference implementation ensures compatibility with POSIX behavior.
- Piping commands to minishell (non-interactive mode) allows automated testing without needing expect/pty.
- Separating tests by category makes it easy to isolate failures.
- Some tests (signals, interactive behavior) may require manual verification or an expect-based approach.

**Testing:**
- Run `bash tests/run_tests.sh` from the project root
- All tests should report PASS
- Fix any failing tests by identifying the root cause in the relevant module
- Re-run until all tests pass
- Run `valgrind ./minishell` (on Linux) or `leaks --atExit -- ./minishell` (on macOS) with a sequence of commands to verify no memory leaks

**Edge Cases:**
- Tests that produce different output on different systems (e.g., `ls` output varies)
- Tests involving file paths that may differ between macOS and Linux
- Timing-sensitive tests (pipe buffering, signal delivery)
- Tests requiring cleanup of temporary files

**Commit:** `test: add comprehensive integration test suite`

---

## Implementation Order Dependencies

```
Task 0 (Skeleton) --> Task 1 (Lexer) --> Task 2 (Parser) --> Task 3 (Expander)
                                                                    |
Task 6 (Builtins) --> Task 7 (Integration) <-- Task 4 (Executor - Commands)
                                                        ^
                                            Task 5 (Executor - Pipes)
                                                        |
                                          Task 8 (Signal Polish)
                                                        |
                                          Task 9 (Edge Cases)
                                                        |
                                          Task 10 (Integration Testing)
```

Tasks 0 through 3 are strictly sequential -- each builds on the output of the prior task. Tasks 4 through 6 can be partially parallelized but require Tasks 0-3 to be complete. Task 4 (simple command execution) and Task 6 (builtins) are somewhat independent of Task 5 (pipes). Task 7 integrates everything and requires Tasks 1-6. Tasks 8 through 10 are sequential polish and testing, building on the fully integrated shell.

---

## Bonus Tasks

> **Note:** Bonus is only evaluated if mandatory part is PERFECT. Implement bonus only after ALL mandatory tests pass.

---

### Task 11: Bonus — Lexer and Parser Extensions for &&, ||, Parentheses

**Files:**
- Modify `includes/minishell.h` -- add `TOK_AND`, `TOK_OR`, `TOK_LPAREN`, `TOK_RPAREN` to `t_token_type` enum. Add `AST_AND`, `AST_OR`, `AST_SUBSHELL` to `t_node_type` enum.
- Modify `srcs/lexer/lexer.c` -- extend operator detection for `&&`, `||`, `(`, `)`
- Modify `srcs/parser/parser.c` -- add `parse_list()` function, modify entry point
- Create `srcs/parser/parser_bonus.c` -- `parse_subshell()` and bonus-specific parsing helpers
- Update root Makefile SRCS

**Logic:**

Lexer changes: Extend the operator detection step to check for 2-character operators `&&` and `||` before checking single-character `|`. The greedy order becomes: `>>`, `<<`, `&&`, `||`, `>`, `<`, `|`, `(`, `)`. When `&&` is detected, produce a `TOK_AND` token. When `||` is detected, produce a `TOK_OR` token. When `(` is detected, produce a `TOK_LPAREN` token. When `)` is detected, produce a `TOK_RPAREN` token. All have NULL values like other operator tokens. This must be careful with `|` vs `||` — check the next character before deciding.

Parser changes: The grammar extends with a new top-level rule `list` that handles `&&` and `||`, and a `subshell` rule for parentheses:

```
list       : pipeline (('&&' | '||') pipeline)*
pipeline   : command ('|' command)*
command    : subshell [redirections] | simple_command
subshell   : '(' list ')'
simple_command : (WORD | redirection)+
```

`parse_list(tokens, pos)` becomes the new entry point (replacing `parse_pipeline` as the top-level). It calls `parse_pipeline()` to get the first pipeline. Then, while the current token is `TOK_AND` or `TOK_OR`: save the operator type, advance past the token, parse the next pipeline. Create an `AST_AND` or `AST_OR` node with `left` = accumulated tree and `right` = new pipeline. This produces a left-leaning tree: `a && b || c` becomes `OR(AND(CMD(a), CMD(b)), CMD(c))`.

`parse_command(tokens, pos)` is modified: before checking for WORD tokens, check if the current token is `TOK_LPAREN`. If so, call `parse_subshell()`.

`parse_subshell(tokens, pos)` consumes the `(` token, calls `parse_list()` recursively to parse everything inside, then checks for and consumes the `)` token. If `)` is missing, it's a syntax error: `near unexpected token 'newline'`. Creates an `AST_SUBSHELL` node where the `left` child holds the parsed list and `right` is NULL. After the closing `)`, check for any trailing redirections that apply to the subshell group (e.g., `(echo a) > file`) and attach them to the subshell node's `redirs` vec.

**Syntax errors to handle:**
- `&&` at start of input -> syntax error near `&&`
- `||` at start of input -> syntax error near `||`
- `&&` at end or `||` at end -> syntax error near `newline`
- `echo && && echo` -> syntax error near `&&` (consecutive operators)
- `()` -> syntax error near `)` (empty subshell)
- `(echo hello` -> syntax error near `newline` (unclosed parenthesis)
- `)` without matching `(` -> syntax error near `)`

**Architecture Decisions:**
- `&&` and `||` have equal precedence and are left-associative (evaluated strictly left to right), matching bash behavior. They have LOWER precedence than `|`, so `a | b && c | d` means `(a | b) && (c | d)`.
- Subshell nodes reuse the existing `redirs` vec from `t_ast` so redirections can be applied to the entire subshell output.
- The recursive nature of `parse_list` calling `parse_command` which can call `parse_subshell` which calls `parse_list` again naturally handles nesting like `((a && b) || c)`.

**Testing:**
- `echo a && echo b` -> parses as AST_AND(CMD(echo,a), CMD(echo,b))
- `echo a || echo b` -> parses as AST_OR(CMD(echo,a), CMD(echo,b))
- `echo a && echo b || echo c` -> AST_OR(AST_AND(CMD(echo,a), CMD(echo,b)), CMD(echo,c))
- `(echo a)` -> AST_SUBSHELL containing CMD(echo,a)
- `(echo a && echo b) | cat` -> PIPE(AST_SUBSHELL(AND(...)), CMD(cat))
- `((echo nested))` -> AST_SUBSHELL(AST_SUBSHELL(CMD(echo,nested)))
- `(echo a) > file` -> AST_SUBSHELL with redirs=[REDIR_OUT("file")]
- `a | b && c | d` -> AND(PIPE(a,b), PIPE(c,d)) — pipe binds tighter
- `&&` at start -> syntax error
- `(echo hello` -> syntax error (unclosed paren)
- `()` -> syntax error (empty subshell)

**Commit:** `feat(bonus): extend lexer and parser for &&, ||, and parentheses`

---

### Task 12: Bonus — Executor Extensions for &&, ||, Subshell

**Files:**
- Modify `srcs/executor/executor.c` -- add `AST_AND`, `AST_OR`, `AST_SUBSHELL` cases to `execute_ast()`
- Create `srcs/executor/exec_bonus.c` -- `execute_and()`, `execute_or()`, `execute_subshell()` functions
- Update root Makefile SRCS

**Logic:**

`execute_ast()` dispatcher: Extend the switch/if-else on `ast->type` to handle the three new node types.

`execute_and(ast, shell)` — AST_AND execution:
- Execute the left subtree via `execute_ast(ast->left, shell)`.
- Check `shell->exit_status`. If it is 0 (success), execute the right subtree via `execute_ast(ast->right, shell)`. If non-zero (failure), skip the right subtree entirely (short-circuit).
- The final `exit_status` is whichever command ran last.

`execute_or(ast, shell)` — AST_OR execution:
- Execute the left subtree via `execute_ast(ast->left, shell)`.
- Check `shell->exit_status`. If it is non-zero (failure), execute the right subtree via `execute_ast(ast->right, shell)`. If zero (success), skip the right subtree (short-circuit).
- The final `exit_status` is whichever command ran last.

`execute_subshell(ast, shell)` — AST_SUBSHELL execution:
- Fork a child process.
- **Child:** Set up child signals (SIG_DFL). If the subshell node has redirections, set them up FIRST (same `setup_redirections()` used for commands). Then execute the entire subtree inside the subshell: `execute_ast(ast->left, shell)`. Call `_exit(shell->exit_status)`. The redirect-before-execute order is critical so that all commands in the subshell write to the redirected target.
- **Parent:** Set exec signals (ignore SIGINT/SIGQUIT). `waitpid()` for the child. Capture exit status from the child (WEXITSTATUS if normal exit, 128+sig if killed by signal). Restore interactive signals.
- Because it runs in a forked child, any environment modifications (`export`, `cd`, `unset`) inside the subshell do NOT affect the parent shell. This is identical to how builtins behave in pipes.

**Important details:**
- `&&` and `||` are NOT forked — they run in the parent process. Only subshells fork. This means `false && export X=y` correctly does NOT set X (because the right side is skipped, not because it's in a subshell).
- Redirections on subshell nodes: `(echo a; echo b) > file` — the child sets up `> file` before executing the inner list, so both echo commands write to the file.
- Signal handling during subshell execution follows the same pattern as pipe children: parent ignores signals, child sets SIG_DFL.

**Testing:**
- `true && echo yes` -> prints "yes"
- `false && echo yes` -> prints nothing (right side skipped)
- `true || echo no` -> prints nothing (right side skipped)
- `false || echo yes` -> prints "yes"
- `false && echo a || echo b` -> prints "b" (AND fails, OR catches it)
- `true && false || echo c` -> prints "c"
- `true || false && echo c` -> prints nothing (true succeeds, || skips right; but && is part of right pipeline... wait, need to check precedence). Actually: `true || false && echo c` parses as `OR(true, AND(false, echo c))`. `true` succeeds, so OR short-circuits, never runs the right side. Output: nothing. `$?` = 0.
- `(echo hello)` -> prints "hello"
- `(export X=subshell); echo $X` -> prints empty (X not set in parent). Note: use `;` here but minishell doesn't have `;`. Test as two separate commands: first `(export X=subshell)`, then `echo $X`.
- `(echo a && echo b) | cat` -> prints "a\nb"
- `(false) && echo no` -> prints nothing, exit status 1
- `(true) || echo no` -> prints nothing (OR skips)
- `echo $?` after `false && true` -> "1" (last executed was `false`)
- `echo $?` after `true && false` -> "1" (last executed was `false`)
- `echo $?` after `false || true` -> "0" (last executed was `true`)

**Commit:** `feat(bonus): implement &&, ||, and subshell execution`

---

### Task 13: Bonus — Wildcard Expansion

**Files:**
- Create `srcs/bonus/wildcard.c` -- `expand_wildcards()` entry, directory scanning, result collection
- Create `srcs/bonus/wildcard_match.c` -- `wildcard_match()` pattern matching function
- Modify `srcs/expander/expander.c` -- call wildcard expansion after variable expansion and quote removal
- Modify `includes/minishell.h` -- add wildcard function prototypes
- Update root Makefile SRCS

**Logic:**

Wildcard expansion runs AFTER word splitting — it is the LAST expansion step. The full POSIX/bash order is: variable expansion → quote removal → word splitting → pathname expansion (globbing). It operates on each word in the already-split argv that contains unquoted `*` characters.

**Tracking quoted asterisks:** During the expansion state machine (Task 3), when a `*` character is encountered inside single quotes or double quotes, it must be marked as "not eligible for globbing." One approach: use a parallel boolean array or a special sentinel character (e.g., replace quoted `*` with a non-printable placeholder during expansion, then restore it after globbing). Another approach: track which character positions were quoted in a bitmask or flags array alongside the expanded string.

`expand_wildcards(argv)` — called on the expanded argv vec:
- Iterate through each word in argv.
- For each word, check if it contains any unquoted `*` characters.
- If no unquoted `*`, keep the word as-is and continue.
- If it contains unquoted `*`, call `glob_match(pattern)` to find matching files.
- If matches are found: sort them alphabetically (using a simple insertion sort or any O(n^2) sort since file counts are typically small). Replace the current word with all matches (expanding one argv entry into multiple).
- If no matches found: keep the original pattern as a literal word (do NOT error, do NOT remove it).

`glob_match(pattern)` — returns a list of matching filenames:
- The `*` wildcard only matches against files in the current working directory. It does NOT recurse into subdirectories and does NOT match path components.
- Open the current directory with `opendir(".")`.
- Loop through entries with `readdir()`.
- For each entry: skip `.` and `..` entries. Skip hidden files (names starting with `.`) UNLESS the pattern itself starts with `.`.
- Call `wildcard_match(pattern, filename)` to check if the filename matches the glob pattern.
- Collect all matching filenames into a `t_vec` of strings.
- Close the directory with `closedir()`.

`wildcard_match(pattern, string)` — recursive pattern matcher:
- Walk both the pattern and string character by character.
- If pattern char is `*`: try matching the rest of the pattern against the current string position (zero characters matched by `*`), and if that fails, advance the string by one character and retry (one or more characters matched by `*`). This is a recursive approach. Base case: if pattern is exhausted, string must also be exhausted for a match.
- If pattern char is any other character: it must match the corresponding string character exactly. Advance both.
- This handles patterns like `*.c`, `test*`, `*file*`, `t*t`, etc.
- An iterative two-pointer approach is also valid and avoids stack depth issues for patterns with many `*`.

**Edge cases:**
- `*` alone: matches all non-hidden files in current directory, sorted alphabetically
- `*.c`: matches files ending in `.c`
- `test*`: matches files starting with `test`
- `*test*`: matches files containing `test`
- `"*"` or `'*'`: the `*` was quoted, so it stays literal — no globbing
- `$VAR` where VAR contains `*` (unquoted): in bash, unquoted variable expansion results ARE glob-expanded. `A="*"; echo $A` DOES list files. This is because pathname expansion runs on the final words after word splitting, regardless of where the `*` character came from. Only `"$VAR"` (double-quoted) prevents globbing.
- `.*`: matches hidden files (pattern starts with `.`)
- No matches: `*.xyz` when no such files exist → keeps `*.xyz` as literal
- Multiple `*` in one pattern: `t*s*` matches `tests`, `things`
- Pattern with no `*`: should never reach the glob function (filtered earlier)

**Architecture Decisions:**
- Wildcard expansion is a separate phase that runs after variable expansion. This keeps the expander clean and modular.
- Using `opendir`/`readdir` is required by the 42 subject (these functions are in the allowed function list).
- Alphabetical sorting of matches is important for deterministic, bash-compatible output.
- The recursive pattern matcher is simple but correct. For patterns with many consecutive `*`, they can be collapsed into a single `*` as an optimization (since `**` matches the same as `*` in basic globbing).

**Testing:**
- Create test files: `touch /tmp/test_a.c /tmp/test_b.c /tmp/test_readme.txt`
- `cd /tmp && echo *.c` → "test_a.c test_b.c" (or whatever .c files exist, sorted)
- `cd /tmp && echo test*` → all files starting with "test", sorted
- `echo "*"` → prints literal `*`
- `echo '*'` → prints literal `*`
- `echo *.nonexistent_extension_xyz` → prints literal `*.nonexistent_extension_xyz` (no match)
- `echo *` → all non-hidden files in current dir, sorted
- `echo .*` → hidden files including `.` and `..`
- `VAR="*"; echo $VAR` → lists all non-hidden files (unquoted `$VAR` IS glob-expanded in bash)
- `VAR="*"; echo "$VAR"` → prints literal `*` (double-quoted, no globbing)
- Wildcard in redirect target: `echo hello > *.c` → if exactly one match, redirect to that file. If zero or multiple matches, it's an "ambiguous redirect" error. (This is bash's behavior — check and match.)

**Commit:** `feat(bonus): implement wildcard expansion for current directory`

---

### Task 14: Bonus — Integration Testing

**Files:**
- Modify `tests/run_tests.sh` -- add bonus test section

**Logic:**

Add a dedicated bonus test section to the integration test runner. These tests should only run if the mandatory tests all pass.

**&& and || tests:**
- `true && echo yes` → "yes"
- `false && echo yes` → (empty)
- `true || echo no` → (empty)
- `false || echo no` → "no"
- `false && echo a || echo b` → "b"
- `true && false || echo c` → "c"
- `true || echo a && echo b` → (need to verify: parses as `OR(true, AND(echo a, echo b))`, true succeeds so OR short-circuits, nothing from either echo)
- `false || false || echo last` → "last"
- `true && true && echo all` → "all"
- Exit status after `false && true` → "1"
- Exit status after `true && false` → "1"
- Exit status after `false || true` → "0"

**Parentheses tests:**
- `(echo hello)` → "hello"
- `(echo a && echo b)` → "a\nb"
- `(false) && echo no` → (empty)
- `(true) && echo yes` → "yes"
- `(echo a && echo b) | cat -n` → numbered lines
- `(cd /tmp && pwd)` then `pwd` → second pwd is original dir (subshell isolation)
- `(export X=sub) && echo $X` → echo prints empty (subshell isolation). Actually test as separate lines since mandatory doesn't have &&. Hmm, but this IS the bonus test. Use: `(export X=sub) && echo $X` → empty
- `((echo nested))` → "nested"

**Subshell with redirections:**
- `(echo a; echo b) > /tmp/subout` — wait, minishell doesn't have `;`. Use: `(echo a && echo b) > /tmp/subout` then `cat /tmp/subout` → "a\nb"
- `(cat) < /tmp/subout` → prints content of subout

**Wildcard tests:**
- `echo *.c` in a directory with .c files → lists them sorted
- `echo "*"` → literal `*`
- `echo '*'` → literal `*`
- `echo *.no_match_xyz` → literal `*.no_match_xyz`
- `echo *` → all non-hidden files sorted
- `echo .*` → hidden files

**Syntax error tests:**
- `&& echo` → syntax error
- `echo &&` → syntax error
- `|| echo` → syntax error
- `()` → syntax error
- `(echo hello` → syntax error (unclosed paren)
- `)` → syntax error

**Testing:**
- Run: `bash tests/run_tests.sh`
- All bonus tests should pass
- Verify no regressions in mandatory tests

**Commit:** `test(bonus): add integration tests for &&, ||, parentheses, and wildcards`

---

## Memory Management Guidelines

Follow these rules in EVERY task to ensure zero leaks:

**Per-command lifecycle:**
```
readline ──→ tokenize ──→ parse ──→ expand ──→ execute ──→ cleanup
   │             │           │         │          │           │
 line*        tokens*      AST*    AST modified   run      free_ast
 (free)     (free after  (owns     in-place    commands    free(line)
             parse)     strings)  (free old,              rl_clear
                                  alloc new)
```

**Rule 1 — Every alloc has a free on ALL paths:**
- Success path: normal cleanup at end of loop iteration
- Tokenizer error (NULL): free line, continue
- Parser error (NULL): free tokens, free line, continue
- Expander error: free AST, free line, continue
- Fork failure: close pipe fds, print error, continue

**Rule 2 — fd discipline:**
```
open()/pipe()/dup() ──→ use ──→ close()
  ALWAYS close. No exceptions. Track every fd.

pipe(pipe_fd):
  parent: close BOTH pipe_fd[0] AND pipe_fd[1]
  left child: close pipe_fd[0], dup2 pipe_fd[1]→stdout, close pipe_fd[1]
  right child: close pipe_fd[1], dup2 pipe_fd[0]→stdin, close pipe_fd[0]

dup(STDIN) for save/restore:
  saved = dup(STDIN) → use → dup2(saved, STDIN) → close(saved)
```

**Rule 3 — Expander string ownership:**
- Old argv strings belong to the AST (allocated by parser)
- When expanding, build NEW strings. Free old ones. Replace pointers.
- Never free a string you're still reading from
- Pattern: copy old vec → build new vec → free old strings → free old vec

**Rule 4 — _exit() in children:**
- Forked children MUST call `_exit()`, never `exit()`
- `exit()` flushes stdio buffers (parent will flush again → duplicate output)
- `exit()` runs atexit handlers (may free parent's memory in shared pages)

**Rule 5 — Leak checking commands:**
- macOS: `leaks --atExit -- ./minishell` (readline leaks are allowed)
- Linux: `valgrind --leak-check=full --suppressions=readline.supp ./minishell`

---

## 42 Norm Compliance Checklist

Apply these constraints in EVERY task:

**Function size:** If any function exceeds 25 lines, split it. Common splits:
```
tokenize()         → read_word(), read_operator(), skip_quotes()
parse_command()    → handle_word_token(), handle_redir_token()
expand_word()      → expand_dollar(), process_quotes()
execute_cmd()      → exec_builtin_direct(), exec_external(), exec_bare_redir()
setup_redirections → setup_redir_in(), setup_redir_out(), setup_heredoc_pipe()
builtin_export()   → export_display(), export_set_var()
```

**File size:** Max 5 functions per file. Split plan:
```
lexer.c (5 fn max)          + lexer_utils.c (5 fn max)
parser.c (5 fn max)         + parser_redir.c + heredoc.c
expander.c (5 fn max)       + expand_var.c + expand_utils.c
executor.c (5 fn max)       + exec_cmd.c + exec_redir.c + exec_path.c + exec_pipe.c
builtin_export.c (5 fn max) + builtin_export_display.c (if needed)
signals.c (5 fn max)        + signal_utils.c (if needed)
```

**Other rules:**
- Declare all variables at the top of each function
- No assignments in declarations: `int i;` then `i = 0;` on next line
- Use `while` loops, never `for`
- Use `/* */` comments, never `//`
- Every `.c` file needs the 42 header
- Max 4 parameters per function — use structs to bundle params

---

## Updated Implementation Order (with Bonus)

```
Mandatory:
Task 0 (Skeleton) → Task 1 (Lexer) → Task 2 (Parser) → Task 3 (Expander)
                                                                    ↓
Task 6 (Builtins) → Task 7 (Integration) ← Task 4 (Executor - Commands)
                                                        ↑
                                            Task 5 (Executor - Pipes)
                                                        ↓
                                          Task 8 (Signal Polish)
                                                        ↓
                                          Task 9 (Edge Cases)
                                                        ↓
                                          Task 10 (Integration Testing)

Bonus (only after ALL mandatory tests pass):
Task 10 → Task 11 (Bonus Lexer/Parser) → Task 12 (Bonus Executor)
                                                        ↓
                                          Task 13 (Bonus Wildcards)
                                                        ↓
                                          Task 14 (Bonus Integration Testing)
```
