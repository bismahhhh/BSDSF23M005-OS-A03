#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "myshell.h"

#define PROMPT "myshell> "

int main(void) {
    char *line;

    while (1) {
        line = readline(PROMPT);
        if (!line) { /* EOF (Ctrl-D) */
            printf("\n");
            break;
        }

        char *trimmed = trim_whitespace(line);
        if (trimmed && *trimmed != '\0') {
            add_history(trimmed);

            char **tokens = tokenize(trimmed);
            if (!tokens) {
                free(line);
                continue;
            }

            pipeline_t *pl = parse_pipeline(tokens);
            free_tokens(tokens);

            if (pl) {
                /* builtin: exit */
                if (pl->count == 1 &&
                    pl->commands &&
                    pl->commands[0].argv &&
                    pl->commands[0].argv[0] &&
                    strcmp(pl->commands[0].argv[0], "exit") == 0) {
                    free_pipeline(pl);
                    free(line);
                    break;
                }

                execute_pipeline(pl);
                free_pipeline(pl);
            } else {
                fprintf(stderr, "Parse error\n");
            }
        }

        free(line);
    }

    return 0;
}
