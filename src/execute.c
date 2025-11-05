#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include "myshell.h"

/* Execute pipeline pl.
   - If pl->count == 1: single command, possibly with infile/outfile
   - If pl->count > 1: create (count-1) pipes and fork count children
*/
void execute_pipeline(pipeline_t *pl) {
    if (!pl || pl->count == 0) return;

    int n = pl->count;

    if (n == 1) {
        /* single command with possible redirections */
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            return;
        } else if (pid == 0) {
            command_t *c = &pl->commands[0];

            if (c->infile) {
                int fd = open(c->infile, O_RDONLY);
                if (fd < 0) {
                    fprintf(stderr, "Failed to open input file '%s': %s\n", c->infile, strerror(errno));
                    _exit(1);
                }
                if (dup2(fd, STDIN_FILENO) < 0) { perror("dup2"); close(fd); _exit(1); }
                close(fd);
            }
            if (c->outfile) {
                int fd = open(c->outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0) {
                    fprintf(stderr, "Failed to open output file '%s': %s\n", c->outfile, strerror(errno));
                    _exit(1);
                }
                if (dup2(fd, STDOUT_FILENO) < 0) { perror("dup2"); close(fd); _exit(1); }
                close(fd);
            }

            execvp(c->argv[0], c->argv);
            fprintf(stderr, "execvp(%s) failed: %s\n", c->argv[0], strerror(errno));
            _exit(127);
        } else {
            int status;
            waitpid(pid, &status, 0);
            return;
        }
    }

    /* multiple commands: set up pipes */
    int pipes[2 * (n - 1)];
    for (int i = 0; i < n - 1; ++i) {
        if (pipe(pipes + i*2) < 0) {
            perror("pipe");
            return;
        }
    }

    pid_t *pids = malloc(n * sizeof(pid_t));
    if (!pids) {
        perror("malloc");
        for (int i = 0; i < 2*(n-1); ++i) close(pipes[i]);
        return;
    }

    for (int i = 0; i < n; ++i) {
        pids[i] = fork();
        if (pids[i] < 0) {
            perror("fork");
            /* cleanup: wait for already forked children */
            for (int k = 0; k < i; ++k) waitpid(pids[k], NULL, 0);
            for (int j = 0; j < 2*(n-1); ++j) close(pipes[j]);
            free(pids);
            return;
        } else if (pids[i] == 0) {
            /* child i */
            command_t *c = &pl->commands[i];

            /* if not first, set stdin to previous pipe read end */
            if (i > 0) {
                if (dup2(pipes[(i-1)*2], STDIN_FILENO) < 0) { perror("dup2"); _exit(1); }
            }

            /* if not last, set stdout to this pipe write end */
            if (i < n-1) {
                if (dup2(pipes[i*2 + 1], STDOUT_FILENO) < 0) { perror("dup2"); _exit(1); }
            }

            /* close all pipe fds in child */
            for (int j = 0; j < 2*(n-1); ++j) close(pipes[j]);

            /* handle redirections which override pipes for this command */
            if (c->infile) {
                int fd = open(c->infile, O_RDONLY);
                if (fd < 0) {
                    fprintf(stderr, "Failed to open input file '%s': %s\n", c->infile, strerror(errno));
                    _exit(1);
                }
                if (dup2(fd, STDIN_FILENO) < 0) { perror("dup2"); close(fd); _exit(1); }
                close(fd);
            }
            if (c->outfile) {
                int fd = open(c->outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0) {
                    fprintf(stderr, "Failed to open output file '%s': %s\n", c->outfile, strerror(errno));
                    _exit(1);
                }
                if (dup2(fd, STDOUT_FILENO) < 0) { perror("dup2"); close(fd); _exit(1); }
                close(fd);
            }

            execvp(c->argv[0], c->argv);
            fprintf(stderr, "execvp(%s) failed: %s\n", c->argv[0], strerror(errno));
            _exit(127);
        }
        /* parent continues to create next child */
    }

    /* parent closes pipes and waits for children */
    for (int j = 0; j < 2*(n-1); ++j) close(pipes[j]);

    for (int i = 0; i < n; ++i) {
        int st;
        waitpid(pids[i], &st, 0);
    }

    free(pids);
}
