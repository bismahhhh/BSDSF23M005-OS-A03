#ifndef MYSHELL02_H
#define MYSHELL02_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>

#define MAXARGS 20
#define ARGLEN 256
#define MAX_LEN 1024
#define PROMPT "myshell> "

#define HISTORY_SIZE 20

/* history entry */
typedef struct {
    char *cmd;      /* stored command string */
    long seq;       /* global sequence number (starts at 1) */
} history_entry;

/* function prototypes */
char* read_cmd(const char* prompt, FILE* fp);
char** tokenize(char* cmdline);
int handle_builtin(char** arglist, history_entry history[], long hist_count, long hist_base_seq);
int execute(char* arglist[]);
void add_history(history_entry history[], long *hist_count, long *hist_next_idx, char *cmdline, long *global_seq);
char* get_history_command(history_entry history[], long hist_count, long hist_base_seq, long n);

#endif /* MYSHELL02_H */
