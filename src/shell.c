#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "myshell.h"

/* Trim leading/trailing whitespace in-place; return pointer to trimmed string */
char *trim_whitespace(char *s) {
    if (!s) return NULL;
    while (isspace((unsigned char)*s)) s++;
    if (*s == '\0') return s;
    char *end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
    return s;
}

/* Tokenizer: returns NULL-terminated array of tokens.
   Special single-char tokens: '<', '>', '|'
   Caller must free with free_tokens().
*/
char **tokenize(const char *line) {
    if (!line) return NULL;
    size_t cap = 16, count = 0;
    char **tokens = malloc(cap * sizeof(char*));
    if (!tokens) return NULL;

    const char *p = line;
    while (*p) {
        while (isspace((unsigned char)*p)) p++;
        if (*p == '\0') break;

        if (*p == '<' || *p == '>' || *p == '|') {
            /* single-char token */
            char tmp[2] = {*p, '\0'};
            if (count + 1 >= cap) {
                cap *= 2;
                char **tmpa = realloc(tokens, cap * sizeof(char*));
                if (!tmpa) goto err;
                tokens = tmpa;
            }
            tokens[count++] = strdup(tmp);
            p++;
            continue;
        }

        /* normal token */
        const char *start = p;
        while (*p && !isspace((unsigned char)*p) && *p != '<' && *p != '>' && *p != '|') p++;
        size_t len = (size_t)(p - start);
        char *tok = malloc(len + 1);
        if (!tok) goto err;
        memcpy(tok, start, len);
        tok[len] = '\0';
        if (count + 1 >= cap) {
            cap *= 2;
            char **tmpa = realloc(tokens, cap * sizeof(char*));
            if (!tmpa) { free(tok); goto err; }
            tokens = tmpa;
        }
        tokens[count++] = tok;
    }

    tokens[count] = NULL;
    return tokens;

err:
    for (size_t i = 0; i < count; ++i) free(tokens[i]);
    free(tokens);
    return NULL;
}

void free_tokens(char **tokens) {
    if (!tokens) return;
    for (int i = 0; tokens[i] != NULL; ++i) free(tokens[i]);
    free(tokens);
}

/* Parse tokens into a pipeline_t.
   Very simple parser:
   - Commands separated by '|'
   - '<' followed by filename sets infile for current command
   - '>' followed by filename sets outfile for current command
   No quoting/escaping supported.
*/
pipeline_t *parse_pipeline(char **tokens) {
    if (!tokens) return NULL;

    pipeline_t *pl = calloc(1, sizeof(pipeline_t));
    if (!pl) return NULL;

    int i = 0;
    /* dynamic array for commands */
    int cmd_cap = 4;
    pl->commands = malloc(cmd_cap * sizeof(command_t));
    pl->count = 0;
    /* init first command */
    command_t cur;
    cur.argv = NULL;
    cur.infile = NULL;
    cur.outfile = NULL;
    int argc = 0;
    int argv_cap = 8;

    cur.argv = malloc(argv_cap * sizeof(char*));
    if (!cur.argv) { free(pl->commands); free(pl); return NULL; }

    while (tokens[i]) {
        char *tk = tokens[i];

        if (strcmp(tk, "|") == 0) {
            /* finish current command */
            if (argc == 0) { /* syntax error: empty command */ goto parse_error; }
            cur.argv[argc] = NULL;

            /* append cur to pl->commands */
            if (pl->count + 1 > cmd_cap) {
                cmd_cap *= 2;
                command_t *tmp = realloc(pl->commands, cmd_cap * sizeof(command_t));
                if (!tmp) goto parse_error;
                pl->commands = tmp;
            }
            /* shrink argv to exact size */
            cur.argv = realloc(cur.argv, (argc + 1) * sizeof(char*));
            pl->commands[pl->count++] = cur;

            /* start new command */
            cur.argv = malloc(argv_cap * sizeof(char*));
            if (!cur.argv) goto parse_error;
            argc = 0;
            cur.infile = NULL;
            cur.outfile = NULL;
            i++;
            continue;
        } else if (strcmp(tk, "<") == 0) {
            i++;
            if (!tokens[i]) goto parse_error;
            free(cur.infile);
            cur.infile = strdup(tokens[i]);
            i++;
            continue;
        } else if (strcmp(tk, ">") == 0) {
            i++;
            if (!tokens[i]) goto parse_error;
            free(cur.outfile);
            cur.outfile = strdup(tokens[i]);
            i++;
            continue;
        } else {
            /* regular arg */
            if (argc + 1 >= argv_cap) {
                argv_cap *= 2;
                char **tmp = realloc(cur.argv, argv_cap * sizeof(char*));
                if (!tmp) goto parse_error;
                cur.argv = tmp;
            }
            cur.argv[argc++] = strdup(tk);
            i++;
            continue;
        }
    }

    /* finish last command */
    if (argc == 0) {
        /* nothing to run */
        free(cur.argv);
        if (pl->count == 0) { free(pl->commands); free(pl); return NULL; }
    } else {
        cur.argv[argc] = NULL;
        if (pl->count + 1 > cmd_cap) {
            cmd_cap *= 2;
            command_t *tmp = realloc(pl->commands, cmd_cap * sizeof(command_t));
            if (!tmp) goto parse_error;
            pl->commands = tmp;
        }
        cur.argv = realloc(cur.argv, (argc + 1) * sizeof(char*));
        pl->commands[pl->count++] = cur;
    }

    return pl;

parse_error:
    fprintf(stderr, "Syntax error in command\n");
    /* cleanup */
    if (cur.argv) {
        for (int k = 0; k < argc; ++k) free(cur.argv[k]);
        free(cur.argv);
    }
    /* free any commands already in pl */
    for (int c = 0; c < pl->count; ++c) {
        command_t *cc = &pl->commands[c];
        if (cc->argv) {
            for (int a = 0; cc->argv[a] != NULL; ++a) free(cc->argv[a]);
            free(cc->argv);
        }
        if (cc->infile) free(cc->infile);
        if (cc->outfile) free(cc->outfile);
    }
    free(pl->commands);
    free(pl);
    return NULL;
}

void free_pipeline(pipeline_t *pl) {
    if (!pl) return;
    for (int i = 0; i < pl->count; ++i) {
        command_t *c = &pl->commands[i];
        if (c->argv) {
            for (int j = 0; c->argv[j] != NULL; ++j) free(c->argv[j]);
            free(c->argv);
        }
        if (c->infile) free(c->infile);
        if (c->outfile) free(c->outfile);
    }
    free(pl->commands);
    free(pl);
}
