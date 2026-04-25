/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_heredoc.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/11 18:34:19 by elkan             #+#    #+#             */
/*   Updated: 2026/03/25 18:50:22 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <readline/readline.h>

static void	print_warning(int tty_fd, char *limiter);

static void	heredoc_write(int fd, char *line)
{
	int	index;

	index = 0;
	while (line[index])
		write(fd, &line[index++], 1);
	write(fd, "\n", 1);
}

static void	heredoc_child(t_vars *vars, char *lim, int quote, int write_fd)
{
	char	*line;
	int		lim_len;

	lim_len = ft_strlen(lim);
	setup_signals_child();
	set_handler(SIGQUIT, SIG_IGN);
	line = readline("> ");
	while (line && ft_strncmp(line, lim, lim_len + 1))
	{
		if (!quote)
			line = expand_word(line, &vars->shell, 0);
		heredoc_write(write_fd, line);
		free(line);
		line = readline("> ");
	}
	if (!line)
		print_warning(vars->tty_fd, lim);
	free(line);
	close(write_fd);
	shell_shutdown(vars, 0, NULL);
}

int	get_heredoc(t_vars *vars, char *limiter, int quote, t_vec *cmds)
{
	int		here_d[2];
	pid_t	pid;
	int		wstatus;

	if (pipe(here_d))
		shell_shutdown(vars, 1, "");
	pid = fork();
	if (pid < 0)
		shell_shutdown(vars, 1, "");
	if (pid == 0)
	{
		close(here_d[0]);
		ft_vec_free(cmds);
		heredoc_child(vars, limiter, quote, here_d[1]);
	}
	close(here_d[1]);
	setup_signals_exec();
	waitpid(pid, &wstatus, 0);
	setup_signals_interactive();
	if (WIFSIGNALED(wstatus) && WTERMSIG(wstatus) == SIGINT)
	{
		write(1, "\n", 1);
		return (close(here_d[0]), vars->shell.exit_status = 130, -1);
	}
	return (here_d[0]);
}

static void	print_warning(int tty_fd, char *limiter)
{
	if (tty_fd == 0)
		tty_fd = open("/dev/tty", O_WRONLY);
	if (tty_fd < 0)
		return ;
	ft_dprintf(tty_fd, "bash: warning: here-document delimited by \
end-of-file (wanted '%s')\n", limiter);
}
