/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   shell_shutdown.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: echoo <echoo@42mail.sutd.edu.sg>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/06 10:47:50 by elkan             #+#    #+#             */
/*   Updated: 2026/03/26 21:31:36 by echoo            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdio.h>
#include <stdlib.h>

#include "libft.h"
#include "minishell.h"

/*
** Free everything and terminate the process.
** Called on fatal errors or by the `exit` builtin.
** If print_error is non-NULL, calls perror() first.
*/
void	shell_shutdown(t_vars *vars, int exit_code, char *print_error)
{
	if (print_error)
		perror(print_error);
	clean(vars);
	free(vars->line);
	if (vars->shell.env)
		ft_hashmap_free(vars->shell.env);
	if (vars->shell.cwd)
		free(vars->shell.cwd);
	exit(exit_code);
}
