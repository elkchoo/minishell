/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   builtin_cd_utils.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yiyuli <yy@eyuan.me>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/26 00:00:00 by yiyuli            #+#    #+#             */
/*   Updated: 2026/03/26 18:37:18 by yiyuli         ###      ########.fr      */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"
#include "libft.h"

#include <unistd.h>

static char	*join_stack(char **stk, int top)
{
	char	*result;
	int		i;

	result = ft_strdup("/");
	i = -1;
	while (result && ++i <= top)
	{
		if (i > 0)
			ft_merge_strings(&result, "/");
		ft_merge_strings(&result, stk[i]);
	}
	return (result);
}

static char	*canonicalize(char *path)
{
	char	**parts;
	char	**stk;
	int		i;
	int		top;
	char	*result;

	parts = ft_split(path, '/');
	if (!parts)
		return (NULL);
	stk = malloc(sizeof(char *) * (ft_strlen(path) + 1));
	if (!stk)
		return (ft_free_arrays(parts), NULL);
	top = -1;
	i = -1;
	while (parts[++i])
	{
		if (!ft_strncmp(parts[i], ".", 2))
			;
		else if (!ft_strncmp(parts[i], "..", 3) && top >= 0)
			top--;
		else if (ft_strncmp(parts[i], "..", 3))
			stk[++top] = parts[i];
	}
	result = join_stack(stk, top);
	return (free(stk), ft_free_arrays(parts), result);
}

/*
** Build the logical path for the new PWD. If path is absolute, canonicalize
** it directly. Otherwise prepend old_pwd. If old_pwd does not exist try to
** built it from getcwd and try again. If this fails, there's not enough
** memory, return NULL, the program is cooked.
*/
char	*build_logical_path(char *old_pwd, char *path)
{
	char	*full;
	char	*result;

	if (path[0] == '/')
		return (canonicalize(path));
	if (!old_pwd)
		old_pwd = getcwd(NULL, 0);
	if (!old_pwd)
		return (NULL);
	full = ft_strdup(old_pwd);
	if (!full)
		return (NULL);
	if (!ft_merge_strings(&full, "/") || !ft_merge_strings(&full, path))
		return (free(full), NULL);
	result = canonicalize(full);
	free(full);
	return (result);
}
