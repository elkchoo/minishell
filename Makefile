# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: Elkan Choo <echoo@42mail.sutd.edu.sg>      +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/03/03 22:51:50 by yiyuli            #+#    #+#              #
#    Updated: 2026/03/26 18:35:34 by yiyuli         ###      ########.fr       #
#                                                                              #
# **************************************************************************** #

NAME := minishell

CC := cc
CFLAGS := -Wall -Wextra -Werror
INCLUDES := -I includes -I libft

LIBFT_DIR := libft
LIBFT := $(LIBFT_DIR)/libft.a

RL_DIR := $(shell brew --prefix readline 2>/dev/null)
ifdef RL_DIR
RL_FLAGS := -L$(RL_DIR)/lib -lreadline
INCLUDES += -I$(RL_DIR)/include
else
RL_FLAGS := -lreadline
endif

SRCS := srcs/execute_ast.c srcs/expand_word.c srcs/expand_word_utils.c \
srcs/main.c srcs/parser_2.c srcs/parser.c srcs/setup_pipes.c \
srcs/strip_quotes.c srcs/tokenize.c srcs/builtins/builtin_cd.c \
srcs/builtins/builtin_cd_utils.c \
srcs/builtins/builtin_echo.c srcs/builtins/builtin_env.c \
srcs/builtins/builtin_exit.c srcs/builtins/builtin_export.c \
srcs/builtins/builtin_export_display.c srcs/builtins/builtin_pwd.c \
srcs/builtins/builtin_unset.c srcs/env/env_init.c srcs/free_mem/clean.c \
srcs/free_mem/ft_free_arrays.c srcs/free_mem/shell_shutdown.c \
srcs/ft_dprintf/ft_dprintf.c srcs/ft_dprintf/ft_dprtchar.c \
srcs/ft_dprintf/ft_dprt_hex.c srcs/ft_dprintf/ft_dprtnbr.c \
srcs/ft_dprintf/ft_dprtptr.c srcs/ft_dprintf/ft_dprtstr.c \
srcs/ft_dprintf/ft_dprtuint.c srcs/ft_dprintf/ft_utoa.c \
srcs/ft_dprintf/ft_utohextoa.c srcs/ft_dprintf/ft_vprintf.c \
srcs/signals/signals.c srcs/signals/signal_utils.c \
srcs/utils/check_complete.c srcs/utils/check_end_char.c \
srcs/utils/check_syntax.c srcs/utils/env_to_array.c srcs/utils/error.c \
srcs/utils/ft_isblank.c srcs/utils/get_heredoc.c srcs/utils/get_path.c \
srcs/utils/isblank_split.c srcs/utils/is_operator.c \
srcs/utils/merge_strings.c srcs/utils/w_len.c

OBJS := $(SRCS:.c=.o)

all: $(NAME)

$(LIBFT):
	$(MAKE) -C $(LIBFT_DIR)

$(NAME): $(LIBFT) $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) $(LIBFT) $(RL_FLAGS) -o $(NAME)

%.o: %.c includes/minishell.h
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@ -g

clean:
	$(MAKE) -C $(LIBFT_DIR) clean
	rm -f $(OBJS)

fclean: clean
	$(MAKE) -C $(LIBFT_DIR) fclean
	rm -f $(NAME)

re: fclean all

TEST_SIGNAL_SRCS := srcs/tests/signal_test.c srcs/signals/signals.c
TEST_SIGNAL_OBJS := $(TEST_SIGNAL_SRCS:.c=.o)

test_signal: $(LIBFT) $(TEST_SIGNAL_OBJS)
	$(CC) $(CFLAGS) $(TEST_SIGNAL_OBJS) $(LIBFT) $(RL_FLAGS) -o test_signal
	./test_signal

.PHONY: all clean fclean re test_signal
