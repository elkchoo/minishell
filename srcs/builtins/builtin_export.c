/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   builtin_export.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yiyuli <yy@eyuan.me>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/22 00:00:00 by yiyuli            #+#    #+#             */
/*   Updated: 2026/03/22 00:00:00 by yiyuli           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"
#include "libft.h"

int	builtin_export_display(t_vars *vars, t_shell *shell, t_ast cmd);

/* Check that the name part of an argument is [a-zA-Z_][a-zA-Z0-9_]*. */
static int	validate_name(char *arg)
{
	int	i;
	int	len;

	if (ft_strchr(arg, '='))
		len = ft_strchr(arg, '=') - arg;
	else
		len = ft_strlen(arg);
	if (len == 0 || (!ft_isalpha(arg[0]) && arg[0] != '_'))
		return (0);
	i = 1;
	while (i < len)
	{
		if (!ft_isalnum(arg[i]) && arg[i] != '_')
			return (0);
		i++;
	}
	return (1);
}

/*
** Set or create an env var from "NAME=value".
** If no '=' is present and the key is new, create an export-only entry
** (NULL value) so it shows up in `export` but not in `env`.
*/
static int	export_set_var(t_shell *shell, char *arg)
{
	char	*eq;
	char	*key;
	char	*value;

	eq = ft_strchr(arg, '=');
	if (eq)
	{
		key = ft_substr(arg, 0, eq - arg);
		if (!key)
			return (1);
		value = ft_strdup(eq + 1);
		if (!value)
			return (free(key), 1);
		value = strip_quotes(value, 0);
		if (!value)
			return (free(key), 1);
		if (!ft_hashmap_set(shell->env, key, value))
			return (free(key), free(value), 1);
		return (free(key), 0);
	}
	if (!ft_hashmap_has(shell->env, arg))
		ft_hashmap_set(shell->env, arg, NULL);
	return (0);
}

int	builtin_export(t_vars *vars, t_ast cmd, t_shell *shell)
{
	int	i;
	int	ret;

	if (!cmd.cmds[1])
		return (builtin_export_display(vars, shell, cmd));
	ret = 0;
	i = 1;
	while (cmd.cmds[i])
	{
		if (!validate_name(cmd.cmds[i]))
		{
			print_error("export", cmd.cmds[i], "not a valid identifier");
			ret = 1;
		}
		else if (export_set_var(shell, cmd.cmds[i]))
			ret = 1;
		i++;
	}
	return (ret);
}
