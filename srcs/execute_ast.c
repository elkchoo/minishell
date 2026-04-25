/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   execute_ast.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: echoo <echoo@42mail.sutd.edu.sg>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/18 18:50:47 by Elkan Choo        #+#    #+#             */
/*   Updated: 2026/03/28 22:46:08 by echoo            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"
#include "libft.h"

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>

pid_t		execute_cmd(t_vars *vars, t_ast cmd, t_shell *shell);
void		close_all(t_vars *vars);
int			check_builtin(t_vars *vars, t_ast cmd, t_shell *shell, int cmd_num);
static void	run_parent_builtin(t_vars *vars, int cmd_num, int status);

void	execute_ast(t_vars *vars, t_shell *shell)
{
	int		index;

	vars->cmd_pid = ft_calloc(vars->cmd_count, sizeof(pid_t));
	if (vars->cmd_pid == NULL)
		shell_shutdown(vars, 1, "");
	index = 0;
	while (index < vars->cmd_count)
	{
		if (!vars->ast_data[index].cmd_word)
			vars->cmd_pid[index] = -1;
		else if (vars->ast_data[index].input < 0
			|| vars->ast_data[index].output < 0)
			vars->shell.exit_status = 1;
		else if (!check_builtin(vars, vars->ast_data[index], shell, index))
			vars->cmd_pid[index] = execute_cmd(vars,
					vars->ast_data[index], shell);
		index++;
	}
	close_all(vars);
	wait_children(vars);
}

/* Run a builtin in the parent process (cd, export, unset). */
static void	run_parent_builtin(t_vars *vars, int cmd_num, int status)
{
	vars->shell.exit_status = status;
	vars->cmd_pid[cmd_num] = -1;
}

/*
** If cmd matches a builtin, run it and return 1.
** Parent builtins set pid to -1 so waitpid skips them.
*/
int	check_builtin(t_vars *vars, t_ast cmd, t_shell *shell, int cmd_num)
{
	if (!ft_strncmp(cmd.cmd_word, "echo", 5))
		run_parent_builtin(vars, cmd_num, builtin_echo(cmd));
	else if (!ft_strncmp(cmd.cmd_word, "cd", 3))
		run_parent_builtin(vars, cmd_num, builtin_cd(vars, cmd, shell));
	else if (!ft_strncmp(cmd.cmd_word, "pwd", 4))
		run_parent_builtin(vars, cmd_num, builtin_pwd(cmd, shell));
	else if (!ft_strncmp(cmd.cmd_word, "export", 7))
		run_parent_builtin(vars, cmd_num, builtin_export(vars, cmd, shell));
	else if (!ft_strncmp(cmd.cmd_word, "unset", 6))
		run_parent_builtin(vars, cmd_num, builtin_unset(vars, cmd, shell));
	else if (!ft_strncmp(cmd.cmd_word, "env", 4))
		vars->cmd_pid[cmd_num] = builtin_env(vars, shell, cmd);
	else if (!ft_strncmp(cmd.cmd_word, "exit", 5))
		builtin_exit(vars, cmd.cmds);
	else
		return (0);
	return (1);
}

pid_t	execute_cmd(t_vars *vars, t_ast cmd, t_shell *shell)
{
	pid_t	child;
	char	*path;
	char	**envp;

	child = fork();
	if (child == 0)
	{
		setup_signals_child();
		if (cmd.input < 0 || cmd.output < 0)
			return (1);
		path = get_path(cmd.cmd_word, shell, vars);
		envp = env_to_array(shell);
		if (!envp)
			shell_shutdown(vars, 1, "env_to_array");
		dup2(cmd.input, 0);
		dup2(cmd.output, 1);
		close_all(vars);
		execve(path, cmd.cmds, envp);
		ft_free_arrays(envp);
		free(path);
		shell_shutdown(vars, 1, "execve");
	}
	return (child);
}

void	close_all(t_vars *vars)
{
	int	index;

	index = 0;
	while (index < vars->cmd_count)
	{
		if (vars->ast_data[index].input > 2)
			close(vars->ast_data[index].input);
		if (vars->ast_data[index].output > 2)
			close(vars->ast_data[index].output);
		index++;
	}
}
