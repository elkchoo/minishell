/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   builtin_unset.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yiyuli <yy@eyuan.me>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/22 00:00:00 by yiyuli            #+#    #+#             */
/*   Updated: 2026/03/22 00:00:00 by yiyuli           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"
#include "libft.h"

static int	valid_unset_name(const char *name)
{
	int	i;

	if (!name || !name[0] || (!ft_isalpha(name[0]) && name[0] != '_'))
		return (0);
	i = 1;
	while (name[i])
	{
		if (!ft_isalnum(name[i]) && name[i] != '_')
			return (0);
		i++;
	}
	return (1);
}

/* echoo: From the unset manuual:
   "Unsetting a variable or function that was not previously set shall not
    be considered an error and does not cause the shell to abort."
	
	"EXIT STATUS
        0    All name operands were successfully unset.

       >0    At least one name could not be unset."
	
	I have adjusted unset to match the documentation given. */

/* Remove each named variable from env. Missing names are ignored. */
int	builtin_unset(t_vars *vars, t_ast cmd, t_shell *shell)
{
	int	i;

	(void)vars;
	i = 1;
	while (cmd.cmds[i])
	{
		if (valid_unset_name(cmd.cmds[i]))
			ft_hashmap_del(shell->env, cmd.cmds[i]);
		i++;
	}
	return (0);
}
