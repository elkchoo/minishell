/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   builtin_exit.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/19 22:55:44 by echoo             #+#    #+#             */
/*   Updated: 2026/03/23 17:58:06 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"
#include "libft.h"

#include <stdlib.h>
#include <stdio.h>

int	is_val_num(char *num);

void	builtin_exit(t_vars *vars, char **cmds)
{
	int	exit_code;

	exit_code = 0;
	ft_dprintf(2, "exit\n");
	if (cmds[1])
	{
		if (!is_val_num(cmds[1]))
		{
			ft_dprintf(2, "minishell: exit: %s: numeric argument \
required\n", cmds[1]);
			exit_code = 2;
		}
		else
			exit_code = ft_atoi(cmds[1]);
	}
	shell_shutdown(vars, exit_code, NULL);
}

// if it's a valid number, return 1, else return 0
int	is_val_num(char *num)
{
	while (*num == '-')
		num++;
	while (*num)
	{
		if (!ft_isdigit(*num))
			return (0);
		num++;
	}
	return (1);
}
