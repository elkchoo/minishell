/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   expand_word_utils.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: echoo <echoo@42mail.sutd.edu.sg>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/22 00:00:00 by yiyuli            #+#    #+#             */
/*   Updated: 2026/03/28 22:42:21 by echoo            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

void	unresolved_flag_handler(char c, int *unresolved)
{
	if (c == '\"' && *unresolved == 0)
		*unresolved = 1;
	else if (c == '\"' && *unresolved == 1)
		*unresolved = 0;
}

/* Find the next unquoted $ in str, skipping single-quoted sections
* if bool = 1. */
char	*str_dol_chr(const char *str, int bool)
{
	int	unresolved;

	unresolved = 0;
	while (*str != '\0')
	{
		unresolved_flag_handler(*str, &unresolved);
		if (*str == '\'' && bool && unresolved == 0)
		{
			str++;
			while (*str && *str != '\'')
				str++;
			if (*str)
				str++;
			continue ;
		}
		if (*str == '$')
			return ((char *)str);
		str++;
	}
	return (NULL);
}

/*
** Return the length of a valid variable name starting at s.
** Names match [a-zA-Z_][a-zA-Z0-9_]*. Returns 0 if s
** doesn't start with a letter or underscore.
*/
int	get_var_name_len(char *s)
{
	int	len;

	if (!s || (!ft_isalpha(s[0]) && s[0] != '_'))
		return (0);
	len = 1;
	while (s[len] && (ft_isalnum(s[len]) || s[len] == '_'))
		len++;
	return (len);
}

/*
** Push a single-quoted section (including the quotes) into buf.
** No expansion happens inside single quotes.
** Advances *pos past the closing quote.
*/
int	buf_append_squote(char *word, int *pos, t_vec *buf)
{
	if (!ft_vec_push(buf, &word[(*pos)++]))
		return (0);
	while (word[*pos] && word[*pos] != '\'')
	{
		if (!ft_vec_push(buf, &word[(*pos)++]))
			return (0);
	}
	if (word[*pos] == '\'')
	{
		if (!ft_vec_push(buf, &word[(*pos)++]))
			return (0);
	}
	return (1);
}
