/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   builtin_export_display.c                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yiyuli <yy@eyuan.me>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/22 00:00:00 by yiyuli            #+#    #+#             */
/*   Updated: 2026/03/22 00:00:00 by yiyuli           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"
#include "libft.h"

#include <stdio.h>

/* Collect each key (borrowed pointer, not copied). */
static void	collect_key(const char *key, void *value, void *ctx)
{
	t_export_ctx	*c;

	(void)value;
	c = (t_export_ctx *)ctx;
	c->keys[c->i] = (char *)key;
	c->i++;
}

/* Simple selection sort. Good enough for env-sized data. */
static void	sort_keys(char **keys, int count)
{
	int		i;
	int		j;
	char	*tmp;

	i = 0;
	while (i < count - 1)
	{
		j = i + 1;
		while (j < count)
		{
			if (ft_strcmp(keys[i], keys[j]) > 0)
			{
				tmp = keys[i];
				keys[i] = keys[j];
				keys[j] = tmp;
			}
			j++;
		}
		i++;
	}
}

static void	print_export_entry(t_shell *shell, t_ast cmd, char *key)
{
	char	*value;

	if (key[0] == '_' && key[1] == '\0')
		return ;
	value = ft_hashmap_get(shell->env, key);
	if (value)
		ft_dprintf(cmd.output, "declare -x %s=\"%s\"\n", key, value);
	else
		ft_dprintf(cmd.output, "declare -x %s\n", key);
	(void)cmd;
}

/*
** Print all env vars sorted alphabetically in `declare -x` format.
** Runs in the parent process so export-only entries are visible.
*/
int	builtin_export_display(t_vars *vars, t_shell *shell, t_ast cmd)
{
	t_export_ctx	ctx;
	int				count;
	int				saved_out;

	(void)vars;
	count = ft_hashmap_size(shell->env);
	ctx.keys = ft_calloc(count + 1, sizeof(char *));
	if (!ctx.keys)
		return (1);
	ctx.i = 0;
	ft_hashmap_iter(shell->env, collect_key, &ctx);
	sort_keys(ctx.keys, count);
	saved_out = dup(1);
	dup2(cmd.output, 1);
	count = 0;
	while (count < ctx.i)
		print_export_entry(shell, cmd, ctx.keys[count++]);
	dup2(saved_out, 1);
	close(saved_out);
	free(ctx.keys);
	return (0);
}
