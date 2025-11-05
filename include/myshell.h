#ifndef MYSHELL_H
#define MYSHELL_H

/* Basic command structure */
typedef struct {
    char **argv;    /* NULL-terminated argv */
    char *infile;   /* filename for input redirection, or NULL */
    char *outfile;  /* filename for output redirection, or NULL */
} command_t;

/* Pipeline of commands separated by '|' */
typedef struct {
    command_t *commands; /* dynamically allocated array */
    int count;           /* number of commands */
} pipeline_t;

/* --- Shell parsing & helpers --- */
char *trim_whitespace(char *s);
char **tokenize(const char *line);      /* returns NULL-terminated token array; caller frees with free_tokens */
void free_tokens(char **tokens);

pipeline_t *parse_pipeline(char **tokens); /* build pipeline from tokens; caller must free */
void free_pipeline(pipeline_t *pl);

/* --- Execution --- */
void execute_pipeline(pipeline_t *pl);

#endif /* MYSHELL_H */
