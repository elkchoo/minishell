/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      ::::::   */
/*   ft_hashmap_iter.c                                 :+:      :+:    :+:   */
/*                                                  +:+ +:+           +:+     */
/*   By: yiyuli <yy@eyuan.me>                     +#+  +:+         +#+        */
/*                                              +#+#+#+#+#+      +#+          */
/*   Created: 2026/03/22 00:00:00 by yiyuli           #+#      #+#            */
/*   Updated: 2026/03/22 00:00:00 by yiyuli         ###      ########.fr      */
/*                                                                            */
/* ************************************************************************** */

#include "ft_hashmap_internal.h"

void	ft_hashmap_iter(t_hashmap *map,
		void (*fn)(const char *, void *, void *), void *ctx)
{
	size_t			i;
	size_t			j;
	t_vec			*bucket;
	t_hashmap_entry	*entry;

	if (!map || !fn)
		return ;
	i = 0;
	while (i < map->cap)
	{
		bucket = map->buckets[i];
		if (bucket)
		{
			j = 0;
			while (j < bucket->len)
			{
				entry = ft_vec_get(bucket, j);
				fn(entry->key, entry->value, ctx);
				j++;
			}
		}
		i++;
	}
}

size_t	ft_hashmap_size(t_hashmap *map)
{
	if (!map)
		return (0);
	return (map->size);
}
