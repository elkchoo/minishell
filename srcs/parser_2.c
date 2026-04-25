/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parser_2.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/21 10:17:16 by echoo             #+#    #+#             */
/*   Updated: 2026/03/26 12:12:51 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

static void	parse_token_2(t_vars *vars, t_token *token, int cmd_nbr);
static void	parse_token_3(t_vars *vars, t_token *token, int cmd_nbr);

int	parse_token(t_vars *vars, t_token *token, t_vec *cmds, int cmd_nbr)
{
	int	quotes;

	if (token->type == TOK_WORD)
	{
		if (vars->ast_data[cmd_nbr].cmd_word == NULL)
			vars->ast_data[cmd_nbr].cmd_word = token->value;
		if (!ft_vec_push(cmds, &token->value))
		{
			ft_vec_free(cmds);
			shell_shutdown(vars, 1, "");
		}
	}
	if (token->type == TOK_HEREDOC_DELIMITER)
	{
		quotes = ft_strchr(token->value, '\'') != NULL;
		token->value = strip_quotes(token->value, 0);
		vars->ast_data[cmd_nbr].input = get_heredoc(vars, token->value,
				quotes, cmds);
		if (vars->ast_data[cmd_nbr].input == -1)
			return (0);
	}
	parse_token_2(vars, token, cmd_nbr);
	return (1);
}

// Basically just extends the function while staying within the line count.
static void	parse_token_2(t_vars *vars, t_token *token, int cmd_nbr)
{
	if (token->type == TOK_FD_RDOUT)
	{
		vars->ast_data[cmd_nbr].output
			= open(token->value, O_WRONLY | O_CREAT | O_TRUNC, 0666);
		if (vars->ast_data[cmd_nbr].output < 0)
		{
			ft_dprintf(2, "minishell: ");
			perror(token->value);
		}
	}
	if (token->type == TOK_FD_APPD)
	{
		vars->ast_data[cmd_nbr].output
			= open(token->value, O_WRONLY | O_CREAT | O_APPEND, 0666);
		if (vars->ast_data[cmd_nbr].output < 0)
		{
			ft_dprintf(2, "minishell: ");
			perror(token->value);
		}
	}
	parse_token_3(vars, token, cmd_nbr);
}

// parse_token 3, electric boogaloo.
static void	parse_token_3(t_vars *vars, t_token *token, int cmd_nbr)
{
	if (token->type == TOK_FD_RDIN)
	{
		vars->ast_data[cmd_nbr].input = open(token->value, O_RDONLY);
		if (vars->ast_data[cmd_nbr].input < 0)
		{
			ft_dprintf(2, "minishell: ");
			perror(token->value);
		}
	}
}
