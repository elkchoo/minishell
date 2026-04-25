/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_vprintf.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/25 14:07:51 by Elkan Choo        #+#    #+#             */
/*   Updated: 2026/03/25 16:10:56 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

#include <stdarg.h>
#include <sys/types.h>
#include <unistd.h>

int	ft_print_special(int fd, va_list *ap, int *count, char c);

// I thought this was necessary. Turned out it isn't
int	ft_vdprintf(int fd, const char *s, va_list ap)
{
	int		count;
	va_list	ap_new;

	va_copy(ap_new, ap);
	count = 0;
	while (*s)
	{
		if (*s != '%')
		{
			if (write(fd, s, 1) < 0)
				return (-1);
			count++;
		}
		else if (*(s + 1))
		{
			s++;
			if (ft_print_special(fd, &ap_new, &count, *s) < 0)
				return (-1);
		}
		s++;
	}
	return (count);
}
