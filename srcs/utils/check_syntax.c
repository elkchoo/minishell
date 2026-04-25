/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   check_syntax.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/12 17:17:47 by echoo             #+#    #+#             */
/*   Updated: 2026/03/20 16:27:28 by Elkan Choo       ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include "minishell.h"

void	p_syn_err(t_vars *vars);

// If there are two operators in a row, or an incomplete redirect (input
// ends with a redirect), there is a syntax error. Returns 0 and prints
// "minishell: syntax error\n" to /dev/tty if a syntax error is found,
// returns 1 otherwise.
int	check_syntax(t_vars *vars)
{
	int		index;
	char	**words;
	char	prev_char;

	if (!check_complete(vars->input, vars))
		return (1);
	words = isblank_split(vars->input, 0, 0);
	if (words == NULL)
		shell_shutdown(vars, 1, "");
	prev_char = 0;
	index = 0;
	while (words[index])
	{
		if (is_operator(words[index][0]))
		{
			if (is_operator(prev_char))
				return (ft_free_arrays(words), p_syn_err(vars), 0);
		}
		prev_char = words[index][0];
		index++;
	}
	ft_free_arrays(words);
	if (is_operator(prev_char) && prev_char != '|')
		return (p_syn_err(vars), 0);
	return (1);
}

void	p_syn_err(t_vars *vars)
{
	if (vars->tty_fd == 0)
		vars->tty_fd = open("/dev/tty", O_WRONLY);
	if (vars->tty_fd < 0)
	{
		shell_shutdown(vars, 1, "");
	}
	ft_dprintf(vars->tty_fd, "minishell: syntax error\n");
}
