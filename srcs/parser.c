/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parser.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/06 11:46:31 by elkan             #+#    #+#             */
/*   Updated: 2026/03/25 18:19:57 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

static int	parse_cmd(t_vars *vars, int cmd_nbr, size_t start, size_t end);
static int	parse_loop(t_vars *vars);
static char	**t_vec_to_cmds(t_vars *vars, t_vec *cmds);

int	parse(t_vars *vars)
{
	size_t	index;
	t_token	*dup;

	vars->pipe_count = 0;
	index = 0;
	while (index < vars->tokens->len)
	{
		dup = ft_vec_get(vars->tokens, index);
		if (dup->type == TOK_PIPE)
			vars->pipe_count++;
		index++;
	}
	vars->cmd_count = 1 + vars->pipe_count;
	vars->ast_data = ft_calloc(vars->cmd_count, sizeof(t_ast));
	if (vars->ast_data == NULL)
		shell_shutdown(vars, 1, "");
	if (!parse_loop(vars))
		return (0);
	setup_pipes(vars);
	return (1);
}

static int	parse_loop(t_vars *vars)
{
	int		index;
	size_t	start;
	size_t	token_index;
	t_token	*dup;

	index = 0;
	token_index = 0;
	start = 0;
	while (index < vars->cmd_count)
	{
		dup = ft_vec_get(vars->tokens, token_index);
		if (token_index == vars->tokens->len || dup->type == TOK_PIPE)
		{
			vars->ast_data[index].input = 0;
			vars->ast_data[index].output = 1;
			if (!parse_cmd(vars, index, start, token_index))
				return (0);
			start = token_index + 1;
			index++;
		}
		token_index++;
	}
	return (1);
}

static int	parse_cmd(t_vars *vars, int cmd_nbr, size_t start, size_t end)
{
	t_token	*dup;
	size_t	index;
	t_vec	*cmds;

	vars->ast_data[cmd_nbr].cmd_word = NULL;
	cmds = ft_vec_new(sizeof(char *), 4);
	if (cmds == NULL)
		shell_shutdown(vars, 1, "");
	index = start;
	while (index < end)
	{
		dup = ft_vec_get(vars->tokens, index);
		if (!parse_token(vars, dup, cmds, cmd_nbr))
		{
			ft_vec_free(cmds);
			return (0);
		}
		index++;
	}
	vars->ast_data[cmd_nbr].cmds = t_vec_to_cmds(vars, cmds);
	return (1);
}

static char	**t_vec_to_cmds(t_vars *vars, t_vec *cmds)
{
	char	**to_return;
	char	**dup;
	size_t	index;

	to_return = ft_calloc(cmds->len + 1, sizeof(char *));
	if (to_return == NULL)
	{
		ft_vec_free(cmds);
		shell_shutdown(vars, 1, "");
	}
	index = 0;
	while (index < cmds->len)
	{
		dup = ft_vec_get(cmds, index);
		to_return[index] = *dup;
		index++;
	}
	to_return[index] = NULL;
	ft_vec_free(cmds);
	return (to_return);
}
