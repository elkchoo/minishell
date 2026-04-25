/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   check_end_char.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/12 16:08:43 by echoo             #+#    #+#             */
/*   Updated: 2026/03/23 15:54:40 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdio.h>

#include "minishell.h"
// This program first moves to the last char, checking if a char c exists.
// If not, return 1. Else, move from the last char to last char c,
// checking if another non-blank char exists. If another non-blank char exists,
// return 1. else, there are no non-blank chars after char c, return 0.
int	check_end_char(char *input, char c)
{
	int	index;
	int	char_found;

	char_found = 0;
	index = 0;
	while (input[index])
	{
		if (input[index] == c)
			char_found = 1;
		index++;
	}
	if (!char_found)
		return (1);
	index--;
	while (input[index] != c)
	{
		if (input[index] != ' ' || input[index] != '\t')
			return (1);
		index--;
	}
	return (0);
}
