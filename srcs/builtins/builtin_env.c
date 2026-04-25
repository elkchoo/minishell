/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   builtin_env.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: echoo <echoo@42mail.sutd.edu.sg>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/19 17:35:10 by Elkan Choo        #+#    #+#             */
/*   Updated: 2026/03/22 00:00:00 by yiyuli           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"
#include "libft.h"

#include <stdio.h>

/* Print one KEY=value line. Skips export-only entries (NULL value). */
static void	print_env_entry(const char *key, void *value, void *ctx)
{
	(void)ctx;
	if (value != NULL)
		printf("%s=%s\n", key, (char *)value);
}

pid_t	builtin_env(t_vars *vars, t_shell *shell, t_ast cmd)
{
	pid_t	child;

	child = fork();
	if (child == 0)
	{
		setup_signals_child();
		dup2(cmd.input, 0);
		dup2(cmd.output, 1);
		ft_hashmap_iter(shell->env, print_env_entry, NULL);
		shell_shutdown(vars, 0, NULL);
	}
	return (child);
}
