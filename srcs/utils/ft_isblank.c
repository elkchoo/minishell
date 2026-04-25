/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_isblank.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/11 22:15:09 by echoo             #+#    #+#             */
/*   Updated: 2026/03/23 17:16:30 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

// echoo: Checks for a space or tab char. If there are quotation marks,
// shifts the index to the next quotation mark, if bool is 1. Otherwise, just
// checks if the char is a space. s is the string, i is a pointer to the index
int	ft_isblank(char const *s, int *i, int bool)
{
	char	q;

	if (bool && (s[*i] == '\'' || s[*i] == '\"'))
	{
		q = s[*i];
		(*i)++;
		while (s[*i] && s[*i] != q)
			(*i)++;
	}
	if (s[*i] == ' ' || s[*i] == '\t')
		return (1);
	return (0);
}
