#include "myshell02.h"

/* ---------- read_cmd ---------- */
char* read_cmd(const char* prompt, FILE* fp) {
    printf("%s", prompt);
    fflush(stdout);

    char buffer[MAX_LEN];
    if (fgets(buffer, sizeof(buffer), fp) == NULL) {
        return NULL;
    }
    /* remove newline */
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') buffer[len - 1] = '\0';
    return strdup(buffer);
}

/* ---------- tokenize ---------- */
char** tokenize(char* cmdline) {
    if (cmdline == NULL) return NULL;
    char** arglist = malloc(sizeof(char*) * (MAXARGS + 1));
    if (!arglist) return NULL;
    int argnum = 0;
    char *token = strtok(cmdline, " \t");
    while (token != NULL && argnum < MAXARGS) {
        arglist[argnum] = strdup(token);
        if (!arglist[argnum]) {
            /* free previous */
            for (int i = 0; i < argnum; i++) free(arglist[i]);
            free(arglist);
            return NULL;
        }
        argnum++;
        token = strtok(NULL, " \t");
    }
    arglist[argnum] = NULL;
    return arglist;
}

/* ---------- history helpers ---------- */
/* Add a command to the circular history buffer
   - history: array of HISTORY_SIZE entries
   - hist_count: pointer to current count (<= HISTORY_SIZE)
   - hist_next_idx: pointer to next write index (0..HISTORY_SIZE-1)
   - cmdline: command string (we will strdup it)
   - global_seq: pointer to global sequence counter (increments per stored command)
*/
void free_history_slot(history_entry *slot) {
    if (slot->cmd) {
        free(slot->cmd);
        slot->cmd = NULL;
    }
    slot->seq = 0;
}

void add_history(history_entry history[], long *hist_count, long *hist_next_idx, char *cmdline, long *global_seq) {
    if (!cmdline || strlen(cmdline) == 0) return;

    /* allocate copy */
    char *copy = strdup(cmdline);
    if (!copy) return;

    /* if overwriting existing slot, free previous string */
    free_history_slot(&history[*hist_next_idx]);

    history[*hist_next_idx].cmd = copy;
    history[*hist_next_idx].seq = *global_seq;
    (*global_seq)++;

    /* advance next index */
    *hist_next_idx = (*hist_next_idx + 1) % HISTORY_SIZE;

    if (*hist_count < HISTORY_SIZE) (*hist_count)++;
}

/* get_history_command: return pointer to command string matching absolute sequence number n
   - hist_count: number currently stored
   - hist_base_seq: sequence number of oldest entry (when buffer full hist_base_seq = global_seq - HISTORY_SIZE)
   returns strdup() of command or NULL if not found (caller must free).
*/
char* get_history_command(history_entry history[], long hist_count, long hist_base_seq, long n) {
    if (hist_count == 0) return NULL;

    long oldest_seq;
    if (hist_count < HISTORY_SIZE) {
        oldest_seq = 1;
    } else {
        oldest_seq = hist_base_seq;
    }

    long newest_seq = oldest_seq + hist_count - 1;

    if (n < oldest_seq || n > newest_seq) return NULL;

    /* find index with seq == n */
    for (int i = 0; i < HISTORY_SIZE; i++) {
        if (history[i].seq == n) {
            return strdup(history[i].cmd);
        }
    }
    return NULL;
}

/* ---------- built-in handler (includes history) ----------
   Note: handle_builtin needs history to print with sequence numbers.
   hist_base_seq must be computed by caller and passed (oldest sequence number stored).
*/
int handle_builtin(char **arglist, history_entry history[], long hist_count, long hist_base_seq) {
    if (arglist == NULL || arglist[0] == NULL) return 0;

    /* exit */
    if (strcmp(arglist[0], "exit") == 0) {
        printf("Exiting shell...\n");
        exit(0);
    }

    /* cd */
    if (strcmp(arglist[0], "cd") == 0) {
        if (arglist[1] == NULL) {
            char *home = getenv("HOME");
            if (home == NULL) home = "/";
            if (chdir(home) != 0) perror("cd error");
        } else {
            if (chdir(arglist[1]) != 0) perror("cd error");
        }
        return 1;
    }

    /* help */
    if (strcmp(arglist[0], "help") == 0) {
        printf("Available built-in commands:\n");
        printf("  help  - Display this help message\n");
        printf("  cd <directory> - Change current working directory\n");
        printf("  exit  - Exit the shell\n");
        printf("  jobs  - Placeholder (not implemented yet)\n");
        printf("  history - Show recent commands (last %d)\n", HISTORY_SIZE);
        printf("  !n - Re-execute command number n from history\n");
        return 1;
    }

    /* jobs */
    if (strcmp(arglist[0], "jobs") == 0) {
        printf("Job control not yet implemented.\n");
        return 1;
    }

    /* history */
    if (strcmp(arglist[0], "history") == 0) {
        if (hist_count == 0) {
            printf("No history yet.\n");
            return 1;
        }

        /* compute oldest seq number */
        long oldest_seq;
        if (hist_count < HISTORY_SIZE) oldest_seq = 1;
        else oldest_seq = hist_base_seq;

        /* We want to print entries in chronological order */
        /* Find the starting index (slot with seq == oldest_seq) */
        for (long seq = oldest_seq; seq < oldest_seq + hist_count; seq++) {
            /* find slot with seq */
            for (int i = 0; i < HISTORY_SIZE; i++) {
                if (history[i].seq == seq) {
                    printf("%4ld  %s\n", history[i].seq, history[i].cmd);
                    break;
                }
            }
        }
        return 1;
    }

    return 0; /* not a builtin */
}
