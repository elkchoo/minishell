/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   error.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yiyuli <yy@eyuan.me>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/22 00:00:00 by yiyuli            #+#    #+#             */
/*   Updated: 2026/03/22 00:00:00 by yiyuli           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "minishell.h"
#include "libft.h"

/*
** Print "minishell: cmd: arg: msg\n" to stderr.
** Any of cmd/arg/msg can be NULL and will be skipped.
*/
void	print_error(char *cmd, char *arg, char *msg)
{
	ft_dprintf(2, "minishell: ");
	if (cmd)
		ft_dprintf(2, "%s: ", cmd);
	if (arg)
		ft_dprintf(2, "%s: ", arg);
	if (msg)
		ft_dprintf(2, "%s", msg);
	ft_dprintf(2, "\n");
}
