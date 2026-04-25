/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   isblank_split.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: echoo <echoo@42mail.sutd.edu.sg>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/11 22:10:18 by echoo             #+#    #+#             */
/*   Updated: 2026/03/13 17:47:38 by echoo            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

// TODO: Make this function count operators as individual words and properly
// split the string.

static int	count_words(char const *s)
{
	int	prev_operator;
	int	count;
	int	i;

	count = 0;
	i = 0;
	while (s[i])
	{
		prev_operator = 2;
		while (ft_isblank(s, &i, 0))
			i++;
		if (s[i])
			count++;
		while (s[i] && !ft_isblank(s, &i, 1))
		{
			if (is_operator(s[i]) && prev_operator == 0)
				count++;
			if (!is_operator(s[i]) && prev_operator == 1)
				count++;
			prev_operator = is_operator(s[i]);
			i++;
		}
	}
	return (count);
}

static char	*word_dup(char const *s, int start, int end)
{
	char	*word;
	int		i;

	word = malloc((end - start + 1) * sizeof(char));
	if (!word)
		return (NULL);
	i = 0;
	while (start < end)
		word[i++] = s[start++];
	word[i] = '\0';
	return (word);
}

static void	*free_split(char **split, int size)
{
	int	i;

	i = 0;
	while (i < size)
	{
		free(split[i]);
		i++;
	}
	free(split);
	return (NULL);
}

char	**isblank_split(char const *s, int i, int j)
{
	char	**split;
	int		start;
	int		s_type;

	if (!s)
		return (NULL);
	split = ft_calloc((count_words(s) + 1), sizeof(char *));
	if (!split)
		return (NULL);
	while (j < count_words(s))
	{
		while (ft_isblank(s, &i, 0))
			i++;
		start = i;
		s_type = is_operator(s[start]);
		while (s[i] && !ft_isblank(s, &i, 1) && is_operator(s[i]) == s_type)
			i++;
		split[j] = word_dup(s, start, i);
		if (!split[j++])
			return (free_split(split, j - 1));
	}
	return (split);
}
