/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_free_arrays.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/12 12:19:30 by echoo             #+#    #+#             */
/*   Updated: 2026/03/20 18:30:33 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdlib.h>

// The array** MUST be NULL terminated. Frees all pointed to by pointers in
// the array, then frees the array itself. Sets array to NULL
void	ft_free_arrays(char **array)
{
	size_t	index;

	if (array == NULL)
		return ;
	index = 0;
	while (array[index])
	{
		free(array[index]);
		index++;
	}
	free(array);
	array = NULL;
}
