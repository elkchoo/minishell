/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   builtin_cd.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yiyuli <yy@eyuan.me>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/22 00:00:00 by yiyuli            #+#    #+#             */
/*   Updated: 2026/03/26 18:37:05 by yiyuli         ###      ########.fr      */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"
#include "libft.h"

#include <errno.h>
#include <string.h>
#include <unistd.h>

char	*build_logical_path(char *old_pwd, char *path);

static int	set_oldpwd(t_shell *shell, char *old, char *cwd)
{
	char	*old_dup;

	old_dup = ft_strdup(old);
	if (!old_dup)
		return (free(cwd), 1);
	if (!ft_hashmap_set(shell->env, "OLDPWD", old_dup))
		return (free(old_dup), free(cwd), 1);
	return (0);
}

static int	update_pwd(t_shell *shell, char *cwd)
{
	char	*old;

	old = ft_hashmap_get(shell->env, "PWD");
	free(shell->cwd);
	shell->cwd = ft_strdup(cwd);
	if (old && set_oldpwd(shell, old, cwd))
		return (1);
	if (!ft_hashmap_set(shell->env, "PWD", cwd))
		return (free(cwd), 1);
	return (0);
}

static char	*get_cd_path(t_ast cmd, t_shell *shell, int *err)
{
	char	*path;

	*err = 0;
	if (!cmd.cmds[1])
	{
		path = ft_hashmap_get(shell->env, "HOME");
		if (!path)
		{
			print_error("cd", NULL, "HOME not set");
			*err = 1;
		}
		return (path);
	}
	if (!ft_strncmp(cmd.cmds[1], "-", 2))
	{
		path = ft_hashmap_get(shell->env, "OLDPWD");
		if (!path)
		{
			print_error("cd", NULL, "OLDPWD not set");
			*err = 1;
		}
		return (path);
	}
	return (cmd.cmds[1]);
}

static int	do_chdir(t_shell *shell, char *path, char *logical)
{
	if (chdir(logical) != 0)
	{
		free(logical);
		print_error("cd", path, strerror(errno));
		return (1);
	}
	return (update_pwd(shell, logical));
}

int	builtin_cd(t_vars *vars, t_ast cmd, t_shell *shell)
{
	char	*path;
	char	*logical;
	int		err;

	(void)vars;
	path = get_cd_path(cmd, shell, &err);
	if (err)
		return (1);
	logical = build_logical_path(shell->cwd, path);
	if (!logical)
		return (1);
	if (cmd.cmds[1] && !ft_strncmp(cmd.cmds[1], "-", 2))
		ft_dprintf(cmd.output, "%s\n", logical);
	return (do_chdir(shell, path, logical));
}
