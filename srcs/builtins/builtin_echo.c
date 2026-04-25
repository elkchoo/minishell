/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   builtin_echo.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: echoo <echoo@42mail.sutd.edu.sg>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/19 14:52:39 by Elkan Choo        #+#    #+#             */
/*   Updated: 2026/03/26 21:29:23 by echoo            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"
#include "libft.h"

#include <stdlib.h>
#include <stdio.h>

// returns 1 if string is a flag, 0 otherwise
static int	is_flag(char *s);

// Print arguments to stdout. With -n, skip the trailing newline. Returns 0
// on success, non-zero on failure.
int	builtin_echo(t_ast cmd)
{
	int	newline;
	int	index;
	int	ret;

	index = 1;
	ret = 0;
	newline = (!is_flag(cmd.cmds[index]));
	while (is_flag(cmd.cmds[index]))
		index++;
	if (cmd.cmds[index])
		if (ft_dprintf(cmd.output, "%s", cmd.cmds[index++]) < 0)
			ret = 1;
	while (cmd.cmds[index])
		if (ft_dprintf(cmd.output, " %s", cmd.cmds[index++]) < 0)
			ret = 1;
	if (newline)
		if (ft_dprintf(cmd.output, "\n") < 0)
			ret = 1;
	return (ret);
}

static int	is_flag(char *s)
{
	if (!s)
		return (0);
	if (*s == '-')
	{
		s++;
		if (!*s)
			return (0);
		while (*s && *s == 'n')
			s++;
		if (*s)
			return (0);
		return (1);
	}
	return (0);
}
