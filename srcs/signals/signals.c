/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   signals.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/08 00:00:00 by yiyuli            #+#    #+#             */
/*   Updated: 2026/03/25 16:12:12 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"

// the only global variable. stores which signal was received so the
// main loop can check it after readline returns. nothing else goes here.
volatile sig_atomic_t	g_signal = 0;

// wrapper around sigaction so the four setup functions stay short.
// pass SIG_IGN or SIG_DFL for the built-in behaviors, or one of
// our own handlers below.
void	set_handler(int signo, void (*handler)(int))
{
	struct sigaction	sa;

	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sa.sa_handler = handler;
	sigaction(signo, &sa, NULL);
}

// called when the user hits ctrl-c at the normal prompt. prints a
// newline, wipes the current input, and redraws a fresh prompt.
// we don't call exit or longjmp -- just record the signal number
// and let readline return naturally.
static void	handle_sigint_prompt(int signo)
{
	g_signal = signo;
	write(1, "\n", 1);
	rl_on_new_line();
	rl_replace_line("", 0);
	rl_redisplay();
}

// install before each readline() call in the main prompt loop.
// ctrl-c clears the line and redraws, ctrl-\ does nothing.
void	setup_signals_interactive(void)
{
	set_handler(SIGINT, handle_sigint_prompt);
	set_handler(SIGQUIT, SIG_IGN);
}

// install in the parent right before waiting on a forked child.
// both signals are ignored so the parent shell survives ctrl-c
// and ctrl-\ while the child runs.
void	setup_signals_exec(void)
{
	set_handler(SIGINT, SIG_IGN);
	set_handler(SIGQUIT, SIG_IGN);
}
