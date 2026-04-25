/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   builtin_pwd.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/19 16:14:18 by Elkan Choo        #+#    #+#             */
/*   Updated: 2026/03/26 18:10:57 by yiyuli         ###      ########.fr      */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

pid_t	builtin_pwd(t_ast cmd, t_shell *shell)
{
	char	*buf;

	if (shell->cwd)
	{
		ft_dprintf(cmd.output, "%s\n", shell->cwd);
		return (0);
	}
	buf = getcwd(NULL, 0);
	if (buf == NULL)
		return (1);
	ft_dprintf(cmd.output, "%s\n", buf);
	free(buf);
	return (0);
}
