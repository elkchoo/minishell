/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   setup_pipes.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/18 15:28:03 by Elkan Choo        #+#    #+#             */
/*   Updated: 2026/03/18 19:26:26 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

void	setup_pipes(t_vars *vars)
{
	int	index;

	vars->pipes = NULL;
	if (vars->pipe_count)
	{
		vars->pipes = ft_calloc(vars->pipe_count, sizeof(int [2]));
		if (vars->pipes == NULL)
			shell_shutdown(vars, 1, "");
	}
	index = 0;
	while (index < vars->pipe_count)
	{
		if (pipe(vars->pipes[index]))
			shell_shutdown(vars, 1, "");
		vars->ast_data[index].output = vars->pipes[index][1];
		vars->ast_data[index + 1].input = vars->pipes[index][0];
		index++;
	}
}
