/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   w_len.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/16 22:33:01 by echoo             #+#    #+#             */
/*   Updated: 2026/03/23 15:55:25 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"
#include "libft.h"

// gets the length of a word, counting until it finds the end of the string,
// a '"', or a blank space, with blank space defined as ' ' or '\t'.
int	w_len(char *word)
{
	int	count;

	count = 0;
	while (word[count] && !ft_isblank(word, &count, 0) && word[count] != '\"')
		count++;
	return (count);
}
