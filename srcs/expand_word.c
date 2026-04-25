/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   expand_word.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yiyuli <yy@eyuan.me>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/16 21:16:24 by echoo             #+#    #+#             */
/*   Updated: 2026/03/23 00:00:00 by yiyuli           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

int		get_var_name_len(char *s);
int		buf_append_squote(char *word, int *pos, t_vec *buf);
void	unresolved_flag_handler(char c, int *unresolved);

/* Push a whole string into the vec buffer, char by char. */
static int	buf_append_str(t_vec *buf, char *s)
{
	while (*s)
	{
		if (!ft_vec_push(buf, s))
			return (0);
		s++;
	}
	return (1);
}

/* Format an int into a stack buffer and push digits into buf. */
static int	buf_append_nbr(t_vec *buf, int n)
{
	char	tmp[12];
	int		i;
	long	num;

	num = n;
	i = 11;
	tmp[i] = '\0';
	if (num < 0)
		num = -num;
	if (num == 0)
		tmp[--i] = '0';
	while (num > 0)
	{
		tmp[--i] = '0' + (num % 10);
		num /= 10;
	}
	if (n < 0)
		tmp[--i] = '-';
	return (buf_append_str(buf, &tmp[i]));
}

/* Look up $NAME or $? and push the value into buf. */
static int	buf_append_var(char *word, int *pos, t_shell *sh, t_vec *buf)
{
	char	*name;
	char	*value;
	int		len;

	if (word[*pos + 1] == '?')
	{
		*pos += 2;
		return (buf_append_nbr(buf, sh->exit_status));
	}
	len = get_var_name_len(word + *pos + 1);
	if (len == 0)
	{
		(*pos)++;
		return (buf_append_str(buf, "$"));
	}
	name = ft_substr(word, *pos + 1, len);
	if (!name)
		return (0);
	*pos += 1 + len;
	value = ft_hashmap_get(sh->env, name);
	free(name);
	if (value)
		return (buf_append_str(buf, (char *)value));
	return (1);
}

/* Walk the input, copying chars and expanding $ references. */
static int	build_expanded(char *word, t_shell *shell, t_vec *buf, int bool)
{
	int	i;
	int	unresolved;

	i = 0;
	unresolved = 0;
	while (word[i])
	{
		unresolved_flag_handler(word[i], &unresolved);
		if (word[i] == '\'' && bool && unresolved == 0)
		{
			if (!buf_append_squote(word, &i, buf))
				return (0);
		}
		else if (word[i] == '$')
		{
			if (!buf_append_var(word, &i, shell, buf))
				return (0);
		}
		else
		{
			if (!ft_vec_push(buf, &word[i++]))
				return (0);
		}
	}
	return (1);
}

/*
** Expand $VAR and $? in the input string.
** Uses t_vec as a growable byte buffer — doubles capacity on resize
** so the total cost is O(n) instead of O(n^2) from repeated strjoin.
** Frees the original string on success, returns it unchanged if no $.
** Processes quotations as metachars if bool is non-zero.
*/
char	*expand_word(char *word, t_shell *shell, int bool)
{
	t_vec	*buf;
	char	*result;
	char	nul;

	if (!str_dol_chr(word, bool))
		return (word);
	buf = ft_vec_new(1, ft_strlen(word) + 1);
	if (!buf)
		return (free(word), NULL);
	if (!build_expanded(word, shell, buf, bool))
		return (ft_vec_free(buf), free(word), NULL);
	nul = '\0';
	if (!ft_vec_push(buf, &nul))
		return (ft_vec_free(buf), free(word), NULL);
	result = buf->data;
	buf->data = NULL;
	ft_vec_free(buf);
	free(word);
	return (result);
}
