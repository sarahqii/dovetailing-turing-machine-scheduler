#pragma once

#include <stdbool.h>
#include <stdio.h>

/*
 * machine.h - Turing machine description (Machine) and one running
 * computation of it (Task).
 *
 * A Machine is read-only and can be shared by many Tasks, like one
 * executable file running as several processes.
 */

/* ---------- Symbols ---------- */

/*
 * Tape symbols are stored as chars: '0', '1', and a blank.
 * Language machines use '_' as the blank; Busy Beaver machines use '0'.
 * The rule table is indexed by sym_index(c): '0' -> 0, '1' -> 1, '_' -> 2.
 */
#define NUM_SYMBOLS 3

/* Map a tape symbol to its column in the rule table, or -1 if invalid. */
int sym_index(char c);

/* ---------- Machine (static description) ---------- */

#define MOVE_L (-1)
#define MOVE_R (+1)
#define NO_STATE (-1)

typedef struct Transition_Rules {
    bool defined;     /* false = no rule here, the machine rejects */
    char write;       /* symbol written to the current cell */
    int move;         /* MOVE_L or MOVE_R */
    int next_state;
} Rules;

typedef struct Machine {
    int num_states;   /* states are numbered 0 .. num_states-1 */
    int start;
    int accept;       /* accept state (the halt state for Busy Beaver) */
    int reject;       /* reject state, or NO_STATE if there is none */
    char blank;       /* '_' for language machines, '0' for Busy Beaver */
    Rules* rules;     /* num_states * NUM_SYMBOLS entries, see RULE() */
} Machine;

/* The rule for (state, symbol char) in machine m. */
#define RULE(m, q, c) ((m)->rules[(q) * NUM_SYMBOLS + sym_index(c)])

/* Free the rule table owned by m. */
void machine_destroy(Machine* m);

/* ---------- Task (one running computation) ---------- */

typedef enum {
    TASK_RUNNING,        /* has not halted yet */
    TASK_ACCEPT,         /* reached the accept (or halt) state */
    TASK_REJECT,         /* reached the reject state or a missing rule */
    TASK_LIMIT_REACHED,  /* hit the step or tape cap: result is UNKNOWN */
    TASK_CANCELLED       /* answer no longer needed by its construction */
} TaskStatus;

/* Name of a status for printing, e.g. "ACCEPT". */
const char* status_name(TaskStatus s);

/* Upper bound on tape cells per task, so a runaway machine cannot eat memory. */
#define TAPE_CAP (1 << 20)

typedef struct Task {
    int id;
    const Machine* machine;  /* shared, read-only */
    int state;

    /*
     * Two-way infinite tape: only the visited part is stored. The buffer
     * grows on demand in both directions, up to TAPE_CAP cells.
     */
    char* tape;
    int tape_size;
    int head;                /* index into tape[0 .. tape_size-1] */

    long steps;              /* steps executed so far */
    TaskStatus status;
} Task;

/*
 * Set up t to run machine m on input (a string of '0'/'1' chars; "" is
 * allowed). The head starts on the first input symbol.
 * Returns 0 on success, -1 on error.
 */
int task_init(Task* t, int id, const Machine* m, const char* input);

/* Free the tape owned by t. Does not free the Machine. */
void task_destroy(Task* t);

/* Execute one step. Returns the task's status afterwards. */
TaskStatus step(Task* t);

/*
 * Run at most k steps, stopping early if the task halts.
 * This is one scheduling quantum. Returns the task's status afterwards.
 */
TaskStatus run_quantum(Task* t, long k);

/* Print the tape with the head marked, e.g. "01[1]0 state=2". For debugging. */
void task_print(const Task* t, FILE* out);

/* ---------- Parser (parser.c) ---------- */

/*
 * Read a TM description from file into m. See parser.c for the format.
 * Returns 0 on success, -1 on error (a message is printed to stderr).
 */
int read_tm(FILE* file, Machine* m);