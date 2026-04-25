*This project has been created as part of the 42 curriculum by yiyuli, echoo.*

# Minishell

## Description

just type man bash in your shell, and enjoy

### Features

bash with less functions

## Instructions

make, and run `./minishell`

## Resources

- man bash man!
- subject.pdf

### AI Usage

our claude best friend were used for:
- figure out wtf is `_` (turns out bash hides it from export on purpose, thanks for nothing documentation)
- you know different bash version have total different behavior???
- man bash
- like is bash's job to handle OLDPWD (yeah it shouldn't be bash's job developer log said that but who cares)
- man bash 
- $? (why does everything need a special case)
- why does macos readline need stdio.h but linux doesn't. homebrew moment
- "Quit: 3" vs "Quit (core dumped)" - literally who give af but we spent 10 min of our life on this
- asking "is this undefined behavior" , and what you expecting ofc the answer is always yes
- debugging signal handlers at 2am because ctrl-c did something weird
- man bash 
