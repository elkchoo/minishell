/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   clean.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/05 18:18:18 by Elkan Choo        #+#    #+#             */
/*   Updated: 2026/03/05 18:42:35 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

#include <stdlib.h>

void	clean_tokens(t_vars *vars);
void	clean_ast(t_vars *vars);
void	clean_pipes_and_cmd_pid(t_vars *vars);

void	clean(t_vars *vars)
{
	clean_tokens(vars);
	clean_ast(vars);
	clean_pipes_and_cmd_pid(vars);
}

// frees memory that stores the ASTs. Note that the strings that the AST
// point to do not need to be freed because the tokens also point to those
// memory addresses, so those strings are already freed in clean tokens.
void	clean_ast(t_vars *vars)
{
	int	index;

	if (vars->ast_data)
	{
		index = 0;
		while (index < vars->cmd_count)
		{
			if (vars->ast_data[index].input > 2)
				close(vars->ast_data[index].input);
			if (vars->ast_data[index].output > 2)
				close(vars->ast_data[index].output);
			free(vars->ast_data[index].cmds);
			index++;
		}
		free(vars->ast_data);
		vars->ast_data = NULL;
	}
}

// frees memory that stores tokens and memory that store the user's input
void	clean_tokens(t_vars *vars)
{
	t_token	*dup;
	size_t	index;

	if (vars->tokens)
	{
		index = 0;
		while (index < vars->tokens->len)
		{
			dup = ft_vec_get(vars->tokens, index);
			if (dup->value)
				free(dup->value);
			index++;
		}
		ft_vec_free (vars->tokens);
		vars->tokens = NULL;
	}
	free(vars->input);
}

void	clean_pipes_and_cmd_pid(t_vars *vars)
{
	if (vars->pipes)
	{
		free(vars->pipes);
		vars->pipes = NULL;
	}
	if (vars->cmd_pid)
	{
		free(vars->cmd_pid);
		vars->cmd_pid = NULL;
	}
}
