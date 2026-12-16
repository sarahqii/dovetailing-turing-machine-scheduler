/*
 * parser.c - Read a Turing machine description file (.tm).
 *
 * Format: one item per line. '#' starts a comment; blank lines are ignored.
 * States are numbered 0 .. N-1. The header lines must come before the rules.
 *
 *     # even_ones.tm : accepts strings with an even number of 1s
 *     states 4
 *     start 0
 *     accept 2
 *     reject 3          # optional; omit for machines with no reject state
 *     blank _           # optional; default '_' (Busy Beaver machines use 0)
 *
 *     # state read write move next
 *     0 0 0 R 0
 *     0 1 1 R 1
 *     0 _ _ R 2
 *     1 0 0 R 1
 *     1 1 1 R 0
 *     1 _ _ R 3
 *
 * Symbols are '0', '1', and '_'. Moves are L or R.
 * Any (state, symbol) pair without a rule makes the machine reject.
 */
#define _GNU_SOURCE  /* for getline() */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "machine.h"

/* Print a parse error with its line number. */
static void parse_error(int line_no, const char* msg) {
    fprintf(stderr, "Error on line %d: %s\n", line_no, msg);
}

/* Cut the line at the first '#', so comments are ignored. */
static void strip_comment(char* line) {
    char* hash = strchr(line, '#');
    if (hash != NULL) {
        *hash = '\0';
    }
}

/* Return 1 if the line has only whitespace. */
static int is_blank_line(const char* line) {
    for (; *line != '\0'; line++) {
        if (*line != ' ' && *line != '\t' && *line != '\n' && *line != '\r') {
            return 0;
        }
    }
    return 1;
}

/* Check that a state number is in range. */
static int valid_state(const Machine* m, int q) {
    return q >= 0 && q < m->num_states;
}

/* Parse one rule line "q read write move next" into the rule table. */
static int parse_rule(Machine* m, const char* line, int line_no) {
    int q, next;
    char read, write, move;
    if (sscanf(line, "%d %c %c %c %d", &q, &read, &write, &move, &next) != 5) {
        parse_error(line_no, "expected: state read write move next");
        return -1;
    }
    if (!valid_state(m, q) || !valid_state(m, next)) {
        parse_error(line_no, "state number out of range");
        return -1;
    }
    if (sym_index(read) < 0 || sym_index(write) < 0) {
        parse_error(line_no, "symbol must be 0, 1, or _");
        return -1;
    }
    if (move != 'L' && move != 'R') {
        parse_error(line_no, "move must be L or R");
        return -1;
    }

    Rules* r = &RULE(m, q, read);
    if (r->defined) {
        parse_error(line_no, "duplicate rule for this state and symbol");
        return -1;
    }
    r->defined = true;
    r->write = write;
    r->move = (move == 'L') ? MOVE_L : MOVE_R;
    r->next_state = next;
    return 0;
}

/* Parse one header line "key value". */
static int parse_header(Machine* m, const char* line, int line_no) {
    char key[16];
    char value[16];
    if (sscanf(line, "%15s %15s", key, value) != 2) {
        parse_error(line_no, "expected: key value");
        return -1;
    }

    if (strcmp(key, "blank") == 0) {
        if (sym_index(value[0]) < 0 || value[1] != '\0') {
            parse_error(line_no, "blank must be 0, 1, or _");
            return -1;
        }
        m->blank = value[0];
        return 0;
    }

    int n = (int) strtol(value, NULL, 10);
    if (strcmp(key, "states") == 0) {
        if (m->rules != NULL) {
            parse_error(line_no, "'states' given twice");
            return -1;
        }
        if (n <= 0) {
            parse_error(line_no, "number of states must be positive");
            return -1;
        }
        m->num_states = n;
        /* calloc sets every rule's 'defined' to false. */
        m->rules = calloc((size_t) n * NUM_SYMBOLS, sizeof(Rules));
        if (m->rules == NULL) {
            perror("calloc");
            return -1;
        }
        return 0;
    }

    if (m->rules == NULL) {
        parse_error(line_no, "'states' must come first");
        return -1;
    }
    if (!valid_state(m, n)) {
        parse_error(line_no, "state number out of range");
        return -1;
    }
    if (strcmp(key, "start") == 0) {
        m->start = n;
    } else if (strcmp(key, "accept") == 0) {
        m->accept = n;
    } else if (strcmp(key, "reject") == 0) {
        m->reject = n;
    } else {
        parse_error(line_no, "unknown keyword");
        return -1;
    }
    return 0;
}

int read_tm(FILE* file, Machine* m) {
    if (file == NULL) {
        fprintf(stderr, "read_tm: no file\n");
        return -1;
    }

    /* Defaults; start and accept must be given in the file. */
    m->num_states = 0;
    m->start = NO_STATE;
    m->accept = NO_STATE;
    m->reject = NO_STATE;
    m->blank = '_';
    m->rules = NULL;

    char* line = NULL;
    size_t capacity = 0;
    int line_no = 0;
    int result = 0;

    while (getline(&line, &capacity, file) != -1) {
        line_no++;
        strip_comment(line);
        if (is_blank_line(line)) {
            continue;
        }

        /* Rule lines start with a digit; header lines start with a keyword. */
        const char* p = line;
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (*p >= '0' && *p <= '9') {
            if (m->rules == NULL) {
                parse_error(line_no, "rules must come after 'states'");
                result = -1;
                break;
            }
            result = parse_rule(m, p, line_no);
        } else {
            result = parse_header(m, p, line_no);
        }
        if (result != 0) {
            break;
        }
    }
    free(line);

    if (result == 0 && (m->rules == NULL || m->start == NO_STATE || m->accept == NO_STATE)) {
        fprintf(stderr, "read_tm: missing 'states', 'start', or 'accept'\n");
        result = -1;
    }
    if (result != 0) {
        machine_destroy(m);
    }
    return result;
}