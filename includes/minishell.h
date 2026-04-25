/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   minishell.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: echoo <echoo@42mail.sutd.edu.sg>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/03 00:00:00 by yiyuli            #+#    #+#             */
/*   Updated: 2026/03/26 21:29:33 by echoo            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef MINISHELL_H
# define MINISHELL_H

# include "../libft/libft.h"
# include <fcntl.h>
# include <stdio.h>
# include <readline/history.h>
# include <readline/readline.h>
# include <signal.h>
# include <sys/stat.h>
# include <sys/wait.h>
# include <unistd.h>

// Not declared in all readline headers but available at link time.
void							rl_replace_line(const char *text,
									int clear_undo);

/* ************************************************************************** */
/*                                  Globals                                   */
/* ************************************************************************** */

// Stores the last received signal number. Only this variable may be
// written from a signal handler -- no other shared state is touched.
extern volatile sig_atomic_t	g_signal;

/* ************************************************************************** */
/*                                   Enums                                    */
/* ************************************************************************** */

// Token types produced by the lexer. Each maps to one element in the
// input line: a plain word or one of the shell operators.

// echoo: added TOK_FD tokens to represent FDs that come after >, >> or <.
// Also added TOK_HEREDOC_DELIMITER for the heredoc delimiter
typedef enum e_token_type
{
	TOK_WORD,
	TOK_PIPE,
	TOK_REDIR_IN,
	TOK_REDIR_OUT,
	TOK_HEREDOC,
	TOK_HEREDOC_DELIMITER,
	TOK_APPEND,
	TOK_FD_RDIN,
	TOK_FD_RDOUT,
	TOK_FD_APPD
}								t_token_type;

// AST node types. AST_CMD is a leaf (one simple command). AST_PIPE
// is an internal node whose left/right children sit on each side
// of the pipe.
typedef enum e_node_type
{
	AST_CMD,
	AST_PIPE
}								t_node_type;

/* ************************************************************************** */
/*                                 Structures                                 */
/* ************************************************************************** */

// One lexical token. `value` is the raw text (e.g. a filename or
// the word itself). Operator tokens may have value NULL.

// echoo: actually, my code does need the operator tokens to have value to
// classify them. For example, detecting a ">" requires value to be exactly
// ">". We can make value NULL after that if needed.
typedef struct s_token
{
	t_token_type				type;
	char						*value;
}								t_token;

// echoo: Can you explain what these other structs are for?

// A single redirection attached to a command node.
// `type`: TOK_REDIR_IN, TOK_REDIR_OUT, TOK_HEREDOC, or TOK_APPEND.
// `target`: the filename or heredoc delimiter.
// `quoted`: nonzero when the delimiter was quoted (disables expansion
// inside the heredoc body).
// `heredoc_content`: the collected heredoc text after reading stdin.
typedef struct s_redir
{
	t_token_type				type;
	char						*target;
	int							quoted;
	char						*heredoc_content;
}								t_redir;

// echoo: I think this is not a good format to storing the output of a parse.
// I have commented out the original and made my own.

typedef struct s_ast
{
	char						*cmd_word;
	char						**cmds;
	int							input;
	int							output;
}								t_ast;

/*
** Shell state carried through the entire session.
** env          -- environment variables in a hashmap (owns all values).
** exit_status  -- return value of the last foreground pipeline ($?).
** running      -- 0 when the user runs `exit` or hits ctrl-D.
*/
typedef struct s_shell
{
	t_hashmap					*env;
	int							exit_status;
	int							running;
	char						*cwd;
}								t_shell;

typedef struct s_env_ctx
{
	char						**arr;
	int							i;
	int							ok;
}								t_env_ctx;

typedef struct s_export_ctx
{
	char						**keys;
	int							i;
}								t_export_ctx;

// echoo: Struct to hold all important variables. I find it helps me to stay
// norm compliant by getting around the function parameter limit.

// unresolved is a boolean flag that represents if the input has any unresolved
// quotes. Unresolved == 0,  means there are no quotation marks to be resolved.
typedef struct s_everything
{
	t_vec						*tokens;
	t_token_type				prev_type;
	char						*input;
	char						*line;
	char						unresolved;
	t_ast						*ast_data;
	int							cmd_count;
	int							pipe_count;
	int							(*pipes)[2];
	pid_t						*cmd_pid;
	t_shell						shell;
	int							tty_fd;
	struct stat					sb;
}								t_vars;

/* ************************************************************************** */
/*                                   Lexer                                    */
/* ************************************************************************** */

// echoo: now directly edits tokens * in vars instead of returning.
void							tokenize(t_vars *vars);

// Return 1 if c is a shell metacharacter (space, tab, |, <, >).
int								is_metachar(char c);

// Return 1 if c is an operator character (|, <, >).
int								is_operator(char c);

/* ************************************************************************** */
/*                                  Parser                                    */
/* ************************************************************************** */

// echoo: replaced parameters with the everything struct
// Build an AST from the token list. Prints a syntax error and
// returns NULL when the grammar is invalid (e.g. pipe with no
// command on either side).

// echoo: actually, following bash, we have to check the syntax before the, so
// the return value isn't necessary. I have implemented the syntax checks.
// It still builds all the ASTs, but it's stored directly in the pars struct
// instead of returned.
int								parse(t_vars *vars);

// echoo: Parse each individual token to build the AST. I need another page
// for norm compliance, I couldn't fit the parser into 5 functions :(
int								parse_token(t_vars *vars, t_token *token,
									t_vec *cmds, int cmd_nbr);

// echoo: for each pipe found, call pipe on an int [2], and set the previous
// command's output and next command's input accordingly so the previous
// command pipes into the next command. Assumes that all commands are
// separated by pipes, which does not apply if we do bonuses
void							setup_pipes(t_vars *vars);

// echoo: I replaced the previous prototype with my function from my pipex.
// This function reads from the heredoc until the delimiter or EOF is found,
// writing to a pipe whose standard output is then returned so that the
// heredoc contents can be read. However, as heredoc inputs must be stored as
// history, the heredoc is read using readline instead of get_next_line, and
// this change requires some adjustments that I am working on.
int								get_heredoc(t_vars *vars, char *limiter,
									int quote, t_vec *cmds);

/* ************************************************************************** */
/*                                 Expander                                   */
/* ************************************************************************** */

// Walk the AST and expand every word in-place: resolve $VAR and $?,
// strip quotes. Words that expand to nothing get removed from argv.

// echoo: Since expansion is done before tokenization, this is obsolete
// void							expand_ast(t_vars *vars, t_shell *shell);

// Expand a single word string. Replaces $VAR with its value, $?
// with the last exit status, and removes quote characters.
// Sets *had_quotes to 1 if the word contained quotes (used to
// suppress field splitting later). Caller must free the result.
// Processes quotations as metachars if bool is non-zero.
char							*expand_word(char *word, t_shell *shell,
									int bool);

/* Find the next unquoted $ in str, skipping single-quoted sections
 * if bool = 1. */
char							*str_dol_chr(const char *str, int bool);

/* ************************************************************************** */
/*                                 Executor                                   */
/* ************************************************************************** */

// Entry point for running an AST. Dispatches to execute_cmd or
// execute_pipe depending on the root node type. Updates exit status of last
// command in vars->ret_value
void							execute_ast(t_vars *vars, t_shell *shell);

// Run a single simple command. Builtins run in the current process;
// everything else forks and calls execve. Returns the exit status.
pid_t							execute_cmd(t_vars *vars, t_ast cmd,
									t_shell *shell);

// Apply every redirection in the vector (dup2 for files, feed
// heredoc content through a pipe). Returns 0 on success, 1 if
// any open/dup2 fails.
int								setup_redirections(t_vec *redirs);

// echoo: replaced with my function from pipex, adapted for minishell
// Search PATH for `cmd` and return the full executable path.
// If `cmd` already contains a slash, it is checked directly.
// calls shell_shutdown when the command is not found.
char							*get_path(char *cmd, t_shell *shell,
									t_vars *vars);

// print the file type given by st_mode, followed by a newline, to stderr. This
// function is designed to only for get_path, and it is utterly deranged.
void							prt_file_type(mode_t st_mode);

/* ************************************************************************** */
/*                                 Builtins                                   */
/* ************************************************************************** */

// echoo: Added vars so builtins can call shell_shutodwn for system failures
// like memory problems, and update the return value if it is the last command.

// If the command matches a builtin name (echo, cd, pwd, export, unset, env,
// exit), call the builtin function and return 1, if it is not a builtin,
// return 0.
int								check_builtin(t_vars *vars, t_ast cmd,
									t_shell *shell, int cmd_num);

// completed by echoo
// Print arguments to stdout. With -n, skip the trailing newline. Returns 0
// on success, non-zero on failure. Only failure is if printf fails. Needs ast
// to redirect output to pipes or files.
int								builtin_echo(t_ast cmd);

/* Change the working directory. Updates PWD and OLDPWD in env. */
int								builtin_cd(t_vars *vars, t_ast cmd,
									t_shell *shell);

// completed by echoo
// getcwd doesn't need any parameters, and as far as I know the only
// error possible is if there's insufficient memory for the buffer. So, always
// returns 0, only vars is needed to call shell_shutdown. Needs ast
// to redirect output to pipes or files.
// Print the current working directory to stdout.
pid_t							builtin_pwd(t_ast cmd, t_shell *shell);

// With no args, print all exported variables sorted alphabetically
// in `declare -x` format. With args, add or update variables in env.
int								builtin_export(t_vars *vars, t_ast cmd,
									t_shell *shell);

// Remove each named variable from env. Silently ignores names
// that don't exist.
int								builtin_unset(t_vars *vars, t_ast cmd,
									t_shell *shell);

// completed by echoo. Needs ast to redirect output to pipes or files.
// Print all environment variables (name=value), one per line.
pid_t							builtin_env(t_vars *vars, t_shell *shell,
									t_ast cmd);

// echoo: Implemented, BUT does not increase shlvl.
// Exit the shell. With a numeric arg, use it as the exit code.
// Non-numeric arg prints an error and exits with status 2.
void							builtin_exit(t_vars *vars, char **cmds);

/* ************************************************************************** */
/*                               Environment                                  */
/* ************************************************************************** */

// Copy the envp array into a hashmap for O(1) lookups. Returns the
// populated hashmap.
t_hashmap						*env_init(char **envp);

// echoo: changed parameter to shell so expand_word can use it more easily.
// Also implemented a simple placeholder so I can use it. Replace with your
// hashmap conversion when ready. Also, can the function fail? I assume return
// NULL if fail.

// Convert the hashmap back to a NULL-terminated char** array (the
// format execve expects). Caller must free with free_env_array.
char							**env_to_array(t_shell *shell);

// echoo: I have a ft_free_arrays in my from my libft which would does this.
// Pasting prototype again for clarity.
// Free every string in array, then array itself.
void							ft_free_arrays(char **array);

// echoo: increases environment variable SHLVL by 1. If SHLVL does not exist,
// create SHLVL and set it to 1. Needs to be called when minishell starts.
void							add_shlvl(t_shell *shell, int num);

/* ************************************************************************** */
/*                                 Signals                                    */
/* ************************************************************************** */

// Install handlers for the main prompt loop: SIGINT shows a new
// prompt, SIGQUIT is ignored.
void							setup_signals_interactive(void);
// While a foreground command runs, ignore SIGINT and SIGQUIT so the
// parent shell isn't killed by ctrl-C / ctrl-\.
void							setup_signals_exec(void);
// In the forked child, restore SIGINT and SIGQUIT to default
// (terminate the process).
void							setup_signals_child(void);
// Set a single signal handler via sigaction.
void							set_handler(int signo, void (*handler)(int));
// Return 1 (abort) if ctrl-C was received during readline, clearing
// g_signal and freeing *line. Return 0 to continue normally.
int								check_sigint(t_vars *vars, char **line);
// Wait for all forked children and set exit_status from last child.
void							wait_children(t_vars *vars);

/* ************************************************************************** */
/*                                 Utilities                                  */
/* ************************************************************************** */

// Print "minishell: cmd: arg: msg\n" to stderr. Any of cmd/arg/msg
// can be NULL and will be skipped.
void							print_error(char *cmd, char *arg, char *msg);
// Print "minishell: syntax error near unexpected token `token'\n"
// to stderr.
void							print_syntax_error(char *token);

// Recursively free an AST node, its children, argv vectors, and
// redirection lists.
void							free_ast(t_ast *ast);

// Free every token in the vector, then the vector itself.
void							free_tokens(t_vec *tokens);

// both merge_strings were copied from echoo's libft. Changed to return 1 on
// success and 0 on failure.
int								ft_merge_strings(char **str_1, char *str_2);

// Does the same as merge strings, but adds up to 10 strings to the original
// (can increase if I really want to, but I probably won't need to). Takes
// the strings as variadic variables, thus the var name.Changed to return 1 on
// success and 0 on failure.
int								ft_merge_strings_var(char **str_1,
									int str_to_add_count, ...);

// echoo: I adapted this from ft_split since ft_split can only compare with
// one char. Updated to account for quotations and operator characters. i and
// j should always be 0 (necessary for Norm compliance)
char							**isblank_split(char const *s, int i, int j);

// echoo: checks if shell should ask the user for more input
int								check_complete(char *input, t_vars *vars);

// echoo: frees variables no longer needed for a command cycle so program
// can clearnly execute next commands. Is NOT a shutdown function.
void							clean(t_vars *vars);

/* Free everything and call exit(exit_code). Use when the shell needs to
terminate (fatal errors or `exit` builtin).
If print_error, calls perror(print_error) */
void							shell_shutdown(t_vars *vars, int exit_code,
									char *print_error);

// Returns 0 if char c is the last non-blank char, returns 1 if c is not the
// last non-blank char.
int								check_end_char(char *input, char c);

// if syntax error, return 0 and print to /dev/tty, else return 1
int								check_syntax(t_vars *vars);

// echoo: Checks for a space or tab char. If there are quotation marks,
// shifts the index to the quotation mark, if bool is 1. Otherwise, just
// checks if the char is a space. s is the string, i is a pointer to the index
// returns 1 if the char is blank, 0 if not.
int								ft_isblank(char const *s, int *i, int bool);

// gets the length of a word, counting until it finds the end of the string,
// a ", or a blank space, with blank space defined as ' ' or '\t'.
int								w_len(char *word);

// removes the first layer of quotation marks from a string. q_index represents
// the index from which the function will search for quotes to search. q_index
// should usually be 0.
char							*strip_quotes(char *word, int q_index);

int								ft_dprintf(int fd, const char *s, ...);

// creates a fork,
int								fork_print(t_ast cmd, char *str, ...);

// The array** MUST be NULL terminated. Frees all pointed to by pointers in
// the array, then frees the array itself. Sets array to NULL
void							ft_free_arrays(char **array);

/* ************************************************************************** */
/*                                   Tests                                    */
/* ************************************************************************** */

// Print every token in vars->tokens for debugging.
void							tokenizer_test(t_vars *vars);

// Print all ASTs in vars->ast_data for debugging.
void							parser_test(t_vars *vars);

#endif
