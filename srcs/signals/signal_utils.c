/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   signal_utils.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: echoo <echoo@42mail.sutd.edu.sg>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/23 00:00:00 by yiyuli            #+#    #+#             */
/*   Updated: 2026/04/25 16:58:03 by echoo            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"

void	set_handler(int signo, void (*handler)(int));

void	setup_signals_child(void)
{
	set_handler(SIGINT, SIG_DFL);
	set_handler(SIGQUIT, SIG_DFL);
}

/*
** Check if ctrl-C was pressed during readline. If so, free the line,
** set exit_status to 130, clear g_signal and return 1 (= abort).
*/
int	check_sigint(t_vars *vars, char **line)
{
	if (g_signal != SIGINT)
		return (0);
	free(*line);
	*line = NULL;
	vars->shell.exit_status = 130;
	g_signal = 0;
	return (1);
}

static void	set_signal_status(t_vars *vars, int wstatus)
{
	if (WIFSIGNALED(wstatus))
	{
		if (WTERMSIG(wstatus) == SIGINT)
			ft_dprintf(2, "\n");
		else if (WTERMSIG(wstatus) == SIGQUIT)
			ft_dprintf(2, "Quit (core dumped)\n");
		vars->shell.exit_status = 128 + WTERMSIG(wstatus);
	}
	else if (wstatus >= 0)
		vars->shell.exit_status = WEXITSTATUS(wstatus);
}

/*
** Wait for all forked children. Parent ignores signals while waiting,
** then restores interactive handlers. Maps last child's termination
** status to shell exit_status.
*/
void	wait_children(t_vars *vars)
{
	int	index;
	int	status;
	int	wstatus;

	setup_signals_exec();
	index = 0;
	wstatus = -1;
	while (index < vars->cmd_count)
	{
		if (vars->cmd_pid[index] > 0)
			if (vars->cmd_pid[vars->cmd_count - 1] == wait(&status))
				wstatus = status;
		index++;
	}
	setup_signals_interactive();
	set_signal_status(vars, wstatus);
}

// echoo: IMPORTANT FIX: Previously, wstatus would be set at 0, and in
// set_signal_status, if WEXITSTATUS(wstatus), then the exit code is
// updated. But think of this: What if the command only has a parent
// builtin command? It sets the exit status, then when the program gets
// here, wstatus will be 0, WEXITSTATUS(wstatus) will be true, since
// that's what exit code 0 looks like, and the exit code will be updated
// to 0, overwriting the exit status of parent builtins. I had previously
// made this mistake and fixed it in the same way I've just done: I set
// wstatsus to -1, then only update the exit code if wstatus >= 0. This way, if
// no child process runs, wstatus will fail the conditional and the parent
// builtin exit code is preserved, and if a child process runs, wstatus will
// be updated and will be >= 0 since wstatus is always positive if waitpid sets
// it, and the exit code is updated.

// That wstatus is always positive is logically provable. wstatus only uses
// the lower 16 bits, and the sign of an integer is always the uppermost bit.
// Since wstatus is a bitmask, all other bits not in use must be zeroed or it
// will not produce the right values. Therefore, if wstatus is updated, the
// first bit will be zeroed and wstatus will be interpreted as positive. Of
// course, this assumption only holds if your computer has more than 16 bits.
// But this is a very safe assumption.
