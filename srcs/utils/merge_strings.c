/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   merge_strings.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/02 18:13:03 by elkan             #+#    #+#             */
/*   Updated: 2026/03/05 17:01:39 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

// echoo: copied from my libft. Adjusted so it returns 1 and failure returns 0.
// I usually do the opposite, but I'll adjust to this standard for
// consistency

#include "libft.h"

#include <stdlib.h>
#include <stdarg.h>

int	ft_merge_strings(char **str_1, char *str_2)
{
	char	*dup;
	int		str_1_len;
	int		str_2_len;

	if (*str_1 == NULL || str_2 == NULL)
		return (1);
	str_1_len = ft_strlen(*str_1);
	str_2_len = ft_strlen(str_2);
	dup = malloc(str_1_len + str_2_len + 1);
	if (dup == NULL)
		return (0);
	ft_strlcpy(dup, *str_1, str_1_len + 1);
	ft_strlcpy(dup + str_1_len, str_2, str_2_len + 1);
	free (*str_1);
	*str_1 = dup;
	return (1);
}

int	ft_merge_strings_var(char **str_1, int str_to_add_count, ...)
{
	char	*dup;
	char	*to_add[10];
	int		strlen;
	int		index;
	va_list	ap;

	if (str_to_add_count > 10)
		return (1);
	va_start(ap, str_to_add_count);
	strlen = ft_strlen(*str_1);
	index = 0;
	while (index < str_to_add_count)
	{
		to_add[index] = va_arg(ap, char *);
		strlen += ft_strlen(to_add[index++]);
	}
	dup = malloc(strlen + 1);
	if (dup == NULL)
		return (0);
	ft_strlcpy(dup, *str_1, ft_strlen(*str_1) + 1);
	index = 0;
	while (index < str_to_add_count)
		ft_strlcat(dup, to_add[index++], strlen + 1);
	return (va_end(ap), free(*str_1), *str_1 = dup, 1);
}
