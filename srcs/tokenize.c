/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   tokenize.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: echoo <echoo@42mail.sutd.edu.sg>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/04 15:31:16 by Elkan Choo        #+#    #+#             */
/*   Updated: 2026/03/24 23:02:44 by echoo            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdlib.h>
#include <string.h>

#include "libft.h"
#include "minishell.h"

void			tokenize(t_vars *vars);
t_token_type	detect_type(char *word, t_token_type prev_type);
t_vec			*char_arr_to_tvec(t_vec *to_return, char **array);
void			create_and_add_tok(t_vars *vars, char **array, char *tok_str);

// echoo: This uses a modified ft_split function to split the line into char **
// accounting for quotations, then makes a token for each char * and adds each
// token to the t_vec, then frees the char **. This is necessary since we're
// about to lose the char ** pointer but we still need the char * in memory
// since they're what token->value points to.

// echoo: This is technically inefficient and it would be more technically
// efficient to make an ft_split that turns the char * into a t_vec, skiping
// the conversion into char ** into token **, but doing it this way is easier
// to implement, since ft_split is already implemented, and implementing the
// steps individually is easier than doing char * to token ** from scratch.
// Can refactor later.

void	tokenize(t_vars *vars)
{
	char			**array;
	int				index;

	array = isblank_split(vars->input, 0, 0);
	if (array == NULL)
		shell_shutdown(vars, 1, "");
	vars->prev_type = TOK_WORD;
	index = 0;
	while (array[index])
	{
		create_and_add_tok(vars, array, array[index]);
		index++;
	}
	free (array);
}

void	create_and_add_tok(t_vars *vars, char **array, char *tok_str)
{
	t_token	token;

	token.value = tok_str;
	token.type = detect_type(tok_str, vars->prev_type);
	if (token.type != TOK_HEREDOC_DELIMITER)
		token.value = strip_quotes(token.value, 0);
	vars->prev_type = token.type;
	if (token.value == NULL || !ft_vec_push(vars->tokens, &token))
	{
		ft_free_arrays(array);
		ft_vec_free(vars->tokens);
		vars->tokens = NULL;
		shell_shutdown(vars, 1, "");
	}
}

// echoo: This works as far as I know
t_token_type	detect_type(char *word, t_token_type prev_type)
{
	if (!ft_strcmp(word, "|"))
		return (TOK_PIPE);
	else if (!ft_strcmp(word, "<"))
		return (TOK_REDIR_IN);
	else if (!ft_strcmp(word, ">"))
		return (TOK_REDIR_OUT);
	else if (!ft_strcmp(word, "<<"))
		return (TOK_HEREDOC);
	else if (!ft_strcmp(word, ">>"))
		return (TOK_APPEND);
	else if (prev_type == TOK_APPEND)
		return (TOK_FD_APPD);
	else if (prev_type == TOK_REDIR_IN)
		return (TOK_FD_RDIN);
	else if (prev_type == TOK_REDIR_OUT)
		return (TOK_FD_RDOUT);
	else if (prev_type == TOK_HEREDOC)
		return (TOK_HEREDOC_DELIMITER);
	else
		return (TOK_WORD);
}
