/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   env_init.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yiyuli <yy@eyuan.me>                      +#+  +:+       +#+         */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/22 00:00:00 by yiyuli            #+#    #+#             */
/*   Updated: 2026/03/22 00:00:00 by yiyuli           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

/*
** Split "KEY=value" on the first '=' and insert into the hashmap.
** The hashmap takes ownership of the strdup'd value.
** Entries without '=' (malformed) are skipped.
*/
static int	parse_env_entry(t_hashmap *map, char *entry)
{
	char	*eq;
	char	*key;
	char	*value;

	eq = ft_strchr(entry, '=');
	if (!eq)
		return (1);
	key = ft_substr(entry, 0, eq - entry);
	if (!key)
		return (0);
	value = ft_strdup(eq + 1);
	if (!value)
		return (free(key), 0);
	if (!ft_hashmap_set(map, key, value))
		return (free(key), free(value), 0);
	free(key);
	return (1);
}

/*
** Increment (or create) SHLVL in the hashmap.
** If SHLVL is missing, start at 1. Negative values clamp to 0.
*/
void	add_shlvl(t_shell *shell, int num)
{
	char	*old;
	int		level;
	char	*new_val;

	old = ft_hashmap_get(shell->env, "SHLVL");
	if (old)
		level = ft_atoi(old) + num;
	else
		level = 1;
	if (level < 0)
		level = 0;
	new_val = ft_itoa(level);
	if (!new_val)
		return ;
	if (!ft_hashmap_set(shell->env, "SHLVL", new_val))
		free(new_val);
}

/*
** Build a hashmap from the envp array passed to main().
** Capacity 64, free() as destructor for strdup'd values.
** Returns NULL on allocation failure.
*/
t_hashmap	*env_init(char **envp)
{
	t_hashmap	*map;
	int			i;

	map = ft_hashmap_new(64, free);
	if (!map)
		return (NULL);
	if (!envp)
		return (map);
	i = 0;
	while (envp[i])
	{
		if (!parse_env_entry(map, envp[i]))
			return (ft_hashmap_free(map), NULL);
		i++;
	}
	return (map);
}
