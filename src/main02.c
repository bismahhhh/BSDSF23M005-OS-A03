#include "myshell02.h"

/*
 * main02.c
 * - handles reading input
 * - handles !n expansion BEFORE tokenization and BEFORE adding command to history
 * - maintains history buffer and sequence numbers
 */

int main() {
    char *cmdline = NULL;
    char **arglist = NULL;

    /* history buffer */
    history_entry history[HISTORY_SIZE];
    for (int i = 0; i < HISTORY_SIZE; i++) { history[i].cmd = NULL; history[i].seq = 0; }
    long hist_count = 0;       /* how many entries currently stored (<= HISTORY_SIZE) */
    long hist_next_idx = 0;    /* index where next entry will be written (0..HISTORY_SIZE-1) */
    long global_seq = 1;       /* global sequence number assigned to each command, starts at 1 */
    long hist_base_seq = 1;    /* sequence number of oldest entry currently in buffer (if buffer full) */

    while (1) {
        cmdline = read_cmd(PROMPT, stdin);
        if (cmdline == NULL) {
            /* EOF (Ctrl+D) */
            printf("\n");
            break;
        }

        /* strip leading spaces */
        char *p = cmdline;
        while (*p == ' ' || *p == '\t') p++;

        /* Handle empty line */
        if (*p == '\0') {
            free(cmdline);
            continue;
        }

        /* ---------- Handle !n before tokenization and before adding to history ---------- */
        if (*p == '!') {
            /* parse number after '!' */
            char *numstr = p + 1;
            if (*numstr == '\0') {
                fprintf(stderr, "Usage: !n  (where n is history sequence number)\n");
                free(cmdline);
                continue;
            }
            char *endptr;
            long n = strtol(numstr, &endptr, 10);
            if (endptr == numstr || *endptr != '\0') {
                fprintf(stderr, "Bad history reference: %s\n", numstr);
                free(cmdline);
                continue;
            }

            /* retrieve command string for sequence n */
            char *hist_cmd = get_history_command(history, hist_count, hist_base_seq, n);
            if (hist_cmd == NULL) {
                fprintf(stderr, "No such command in history: %ld\n", n);
                free(cmdline);
                continue;
            }

            /* Replace cmdline with a copy of hist_cmd */
            free(cmdline);
            cmdline = strdup(hist_cmd);
            if (cmdline == NULL) {
                perror("strdup");
                continue;
            }
            /* now proceed with cmdline (the expanded command); the expanded command will be added to history below */
        }

        /* Tokenize */
        arglist = tokenize(cmdline);
        if (arglist == NULL) {
            free(cmdline);
            continue;
        }

        /* Add command string to history (store the expanded command if !n used) */
        add_history(history, &hist_count, &hist_next_idx, cmdline, &global_seq);
        /* if buffer wrapped, ensure hist_base_seq updated inside add_history by comparing global_seq/hist_count */
        if (hist_count == HISTORY_SIZE) {
            hist_base_seq = global_seq - HISTORY_SIZE;
        } else {
            hist_base_seq = 1;
        }

        /* Handle builtin (history is a builtin implemented in handle_builtin) */
        if (!handle_builtin(arglist, history, hist_count, hist_base_seq)) {
            execute(arglist);
        }

        /* free tokenized arglist */
        for (int j = 0; arglist[j] != NULL; j++) {
            free(arglist[j]);
        }
        free(arglist);
        free(cmdline);
        cmdline = NULL;
        arglist = NULL;
    }

    /* cleanup history memory */
    for (int i = 0; i < HISTORY_SIZE; i++) {
        free(history[i].cmd);
    }

    return 0;
}
