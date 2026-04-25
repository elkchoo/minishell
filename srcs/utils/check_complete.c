/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   check_complete.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/05 15:11:50 by Elkan Choo        #+#    #+#             */
/*   Updated: 2026/03/05 16:24:47 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

// if vars->unresolved != 0 it means there are unresolved quotations, if == 0,
// there are no unresolved quotations.

// echoo: This ensures the program gets input across multiple lines
// in case the user types an incomplete command.
// If the input is not complete, return 0. Else, if input is complete, return 1
int	check_complete(char *input, t_vars *vars)
{
	int		index;

	index = 0;
	vars->unresolved = 0;
	while (input[index])
	{
		if (vars->unresolved == 0 && (input[index] == '\''
				|| input[index] == '\"'))
		{
			vars->unresolved = input[index];
		}
		else if (vars->unresolved != 0 && vars->unresolved == input[index])
		{
			vars->unresolved = 0;
		}
		index++;
	}
	if (!check_end_char(input, '|'))
		return (0);
	return (!vars->unresolved);
}

// This function works by scanning the string. If a quotation mark is
// found, set vars->unresolved to the ascii value of the quotation mark to be
// resolved, so it acts as a boolean that there are unresolved quotation marks,
// and also communicates exactly what quotation mark must be resolved. If that
// quotation mark is found, set vars->unresolved to 0. Lastly, the function
// calls check_end_char to see if the last non-blank char is a pipe, as that
// will also cause the shell to wait for more input.
