/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   strip_quotes.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: echoo <echoo@42mail.sutd.edu.sg>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/17 16:15:50 by echoo             #+#    #+#             */
/*   Updated: 2026/03/24 18:29:45 by echoo            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

static int	search_quote(char *word);

// returns NULL if ft_strdup fails
char	*strip_quotes(char *word, int q_index)
{
	char	*to_return;
	int		quote_index[2];
	int		w_index;
	int		tr_index;

	quote_index[0] = search_quote(&word[q_index]) + q_index;
	if (quote_index[0] < 0)
		return (word);
	quote_index[1] = quote_index[0];
	ft_isblank(word, &quote_index[1], 1);
	to_return = ft_calloc(ft_strlen(word) - 2 + 1, 1);
	w_index = 0;
	tr_index = 0;
	while (word[w_index])
	{
		if (w_index != quote_index[0] && w_index != quote_index[1])
			to_return[tr_index++] = word[w_index];
		w_index++;
	}
	free(word);
	if (search_quote(&to_return[quote_index[1] - 1]) >= 0)
		to_return = strip_quotes(to_return, quote_index[1] - 1);
	return (to_return);
}

// returns the index to the first quotation mark in word if there is a
// quotation mark, returns -1 if there is no quotation mark.
static int	search_quote(char *word)
{
	int	index;

	index = 0;
	while (word[index])
	{
		if (word[index] == '\'' || word[index] == '\"')
			return (index);
		index++;
	}
	return (-1);
}
