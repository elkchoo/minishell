/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: echoo <echoo@42mail.sutd.edu.sg>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/04 15:18:21 by Elkan Choo        #+#    #+#             */
/*   Updated: 2026/03/29 00:17:16 by echoo            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdio.h>
#include <string.h>
#include <readline/readline.h>
#include <readline/history.h>

#include "libft.h"
#include "minishell.h"

static void	input_loop(t_vars *vars);
static void	setup(t_vars *vars, char *envp[]);
static int	ensure_complete(t_vars *vars);

int	main(int argc, char **argv, char *envp[])
{
	t_vars	vars;

	setup(&vars, envp);
	while (1)
	{
		input_loop(&vars);
		clean(&vars);
	}
	(void)argc;
	(void)argv;
}

static void	setup(t_vars *vars, char *envp[])
{
	vars->tokens = NULL;
	vars->line = NULL;
	vars->ast_data = NULL;
	vars->pipes = NULL;
	vars->cmd_pid = NULL;
	vars->input = NULL;
	vars->shell.exit_status = 0;
	vars->shell.env = env_init(envp);
	vars->shell.cwd = getcwd(NULL, 0);
	if (!vars->shell.env)
		shell_shutdown(vars, 1, "env_init");
	add_shlvl(&vars->shell, 1);
	vars->tty_fd = 0;
	setup_signals_interactive();
}

static void	process_input(t_vars *vars)
{
	vars->input = expand_word(vars->input, &vars->shell, 1);
	if (vars->input == NULL || vars->tokens == NULL)
		shell_shutdown(vars, 1, "");
	tokenize(vars);
	if (vars->tokens->len)
	{
		if (!parse(vars))
			return ;
		execute_ast(vars, &vars->shell);
	}
}

static void	input_loop(t_vars *vars)
{
	setup_signals_interactive();
	if (g_signal == SIGINT)
	{
		vars->shell.exit_status = 130;
		g_signal = 0;
	}
	vars->input = readline("minishell$ ");
	if (!vars->input)
	{
		ft_dprintf(2, "exit\n");
		shell_shutdown(vars, vars->shell.exit_status, NULL);
	}
	vars->tokens = ft_vec_new(sizeof(t_token), 0);
	if (vars->input[0])
		add_history(vars->input);
	if (!check_syntax(vars))
		return ;
	while (!check_complete(vars->input, vars))
		if (!ensure_complete(vars))
			return ;
	process_input(vars);
}

static int	ensure_complete(t_vars *vars)
{
	setup_signals_interactive();
	if (g_signal == SIGINT)
	{
		vars->shell.exit_status = 130;
		g_signal = 0;
	}
	vars->line = readline("> ");
	if (vars->unresolved && !ft_merge_strings_var(&vars->input, 2,
			"\n", vars->line))
		shell_shutdown(vars, 1, "");
	if (!vars->unresolved && !ft_merge_strings(&vars->input,
			vars->line))
		shell_shutdown(vars, 1, "");
	free(vars->line);
	vars->line = NULL;
	if (!check_syntax(vars))
		return (1);
	return (1);
}
