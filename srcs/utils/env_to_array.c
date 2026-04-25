/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   env_to_array.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yiyuli <yy@eyuan.me>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/16 22:21:44 by echoo             #+#    #+#             */
/*   Updated: 2026/03/22 00:00:00 by yiyuli           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

/* Count entries that have a value (skip export-only vars with NULL). */
static void	count_entry(const char *key, void *value, void *ctx)
{
	int	*count;

	(void)key;
	if (value != NULL)
	{
		count = (int *)ctx;
		(*count)++;
	}
}

/* Build one "KEY=value" string per entry. Skips NULL-value entries. */
static void	build_entry(const char *key, void *value, void *ctx)
{
	t_env_ctx	*c;
	char		*tmp;

	c = (t_env_ctx *)ctx;
	if (!c->ok || value == NULL)
		return ;
	tmp = ft_strjoin(key, "=");
	if (!tmp)
	{
		c->ok = 0;
		return ;
	}
	c->arr[c->i] = ft_strjoin(tmp, (char *)value);
	free(tmp);
	if (!c->arr[c->i])
		c->ok = 0;
	else
		c->i++;
}

/*
** Convert the hashmap back to a NULL-terminated char** for execve().
** Caller must free the result with ft_free_arrays().
** Returns NULL on allocation failure.
*/
char	**env_to_array(t_shell *shell)
{
	int			count;
	t_env_ctx	ctx;

	count = 0;
	ft_hashmap_iter(shell->env, count_entry, &count);
	ctx.arr = ft_calloc(count + 1, sizeof(char *));
	if (!ctx.arr)
		return (NULL);
	ctx.i = 0;
	ctx.ok = 1;
	ft_hashmap_iter(shell->env, build_entry, &ctx);
	if (!ctx.ok)
		return (ft_free_arrays(ctx.arr), NULL);
	return (ctx.arr);
}
