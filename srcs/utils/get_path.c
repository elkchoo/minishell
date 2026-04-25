/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_path.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: echoo <echoo@42mail.sutd.edu.sg>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/14 13:53:28 by Elkan Choo        #+#    #+#             */
/*   Updated: 2026/03/24 12:13:29 by echoo            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

static char	*search_path(char *cmd, t_shell *shell, t_vars *vars);
void		make_full_path(char **to_return, char *path,
				char *cmd, t_vars *vars);

char	*get_path(char *cmd, t_shell *shell, t_vars *vars)
{
	char		*to_return;

	if (ft_strchr(cmd, '/'))
	{
		to_return = ft_strdup(cmd);
		if (to_return == NULL && (write(2, "minishell: ", 12) || 1))
			shell_shutdown(vars, 1, cmd);
		stat(cmd, &vars->sb);
		if (access(cmd, X_OK) == 0 && !S_ISDIR(vars->sb.st_mode))
			return (to_return);
		free(to_return);
		write(2, "minishell: ", 12);
		if (S_ISDIR(vars->sb.st_mode))
			ft_dprintf(2, "%s: Is a directory\n", cmd);
		shell_shutdown(vars, 126, (char *)((uintptr_t)cmd
				* !S_ISDIR(vars->sb.st_mode)));
	}
	if (!*cmd)
	{
		ft_dprintf(2, "'': command not found\n");
		shell_shutdown(vars, 127, NULL);
	}
	return (search_path(cmd, shell, vars));
}

static void	path_not_found(char *cmd, t_vars *vars)
{
	ft_dprintf(2, "%s: No such file or directory\n", cmd);
	shell_shutdown(vars, 127, NULL);
}

static char	*try_path_entry(char **path, char *cmd,
				char *to_return, t_vars *vars)
{
	if (!access(to_return, F_OK))
	{
		if (access(to_return, X_OK) == 0)
			return (ft_free_arrays(path), to_return);
		free(to_return);
		ft_free_arrays(path);
		shell_shutdown(vars, 126, cmd);
	}
	free(to_return);
	return (NULL);
}

/* Look up PATH in the hashmap, split on ':', try each directory. */
static char	*search_path(char *cmd, t_shell *shell, t_vars *vars)
{
	int		index;
	char	*to_return;
	char	**path;
	char	*result;

	if (!ft_hashmap_get(shell->env, "PATH"))
		path_not_found(cmd, vars);
	path = ft_split(ft_hashmap_get(shell->env, "PATH"), ':');
	if (!path)
		shell_shutdown(vars, 1, "ft_split");
	index = 0;
	while (path[index])
	{
		make_full_path(&to_return, path[index++], cmd, vars);
		result = try_path_entry(path, cmd, to_return, vars);
		if (result)
			return (result);
	}
	ft_free_arrays(path);
	ft_dprintf(2, "%s: command not found\n", cmd);
	shell_shutdown(vars, 127, NULL);
	return (NULL);
}

void	make_full_path(char **to_return, char *path, char *cmd, t_vars *vars)
{
	*to_return = ft_strdup(path);
	if (!ft_merge_strings_var(to_return, 2, "/", cmd))
	{
		write(2, "minishell: ", 12);
		shell_shutdown(vars, 1, "");
	}
}
