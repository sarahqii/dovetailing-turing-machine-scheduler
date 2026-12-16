#include "machine.h"

#include <stdlib.h>
#include <string.h>

/* Initial tape buffer size (cells) for short inputs. */
#define TAPE_INIT 16

int sym_index(char c) {
    switch (c) {
        case '0': return 0;
        case '1': return 1;
        case '_': return 2;
        default:  return -1;
    }
}

const char* status_name(TaskStatus s) {
    switch (s) {
        case TASK_RUNNING:       return "RUNNING";
        case TASK_ACCEPT:        return "ACCEPT";
        case TASK_REJECT:        return "REJECT";
        case TASK_LIMIT_REACHED: return "LIMIT_REACHED";
        case TASK_CANCELLED:     return "CANCELLED";
        default:                 return "UNKNOWN";
    }
}

void machine_destroy(Machine* m) {
    free(m->rules);
    m->rules = NULL;
}

/* Set status to ACCEPT/REJECT if the current state is a halting state. */
static void check_halt(Task* t) {
    if (t->state == t->machine->accept) {
        t->status = TASK_ACCEPT;
    } else if (t->state == t->machine->reject) {
        t->status = TASK_REJECT;
    }
}

int task_init(Task* t, int id, const Machine* m, const char* input) {
    int len = (int) strlen(input);
    for (int i = 0; i < len; i++) {
        if (input[i] != '0' && input[i] != '1') {
            fprintf(stderr, "task_init: input must contain only 0 and 1\n");
            return -1;
        }
    }

    int size = TAPE_INIT;
    while (size < len + 1) {
        size *= 2;
    }
    if (size > TAPE_CAP) {
        fprintf(stderr, "task_init: input longer than tape cap\n");
        return -1;
    }

    t->tape = malloc(size);
    if (t->tape == NULL) {
        perror("task_init: malloc");
        return -1;
    }
    memset(t->tape, m->blank, size);
    memcpy(t->tape, input, len);

    t->id = id;
    t->machine = m;
    t->state = m->start;
    t->tape_size = size;
    t->head = 0;
    t->steps = 0;
    t->status = TASK_RUNNING;
    check_halt(t);
    return 0;
}

void task_destroy(Task* t) {
    free(t->tape);
    t->tape = NULL;
}

/*
 * Double the tape buffer so the head can move one cell in direction dir.
 * Growing to the left shifts the contents right (and updates t->head).
 * Returns 0 on success, -1 if the tape would exceed TAPE_CAP or malloc fails.
 */
static int grow_tape(Task* t, int dir) {
    int old_size = t->tape_size;
    int new_size = old_size * 2;
    if (new_size > TAPE_CAP) {
        return -1;
    }

    char* new_tape = malloc(new_size);
    if (new_tape == NULL) {
        return -1;
    }
    memset(new_tape, t->machine->blank, new_size);

    if (dir == MOVE_L) {
        /* Grow to the left: old contents go into the right half. */
        memcpy(new_tape + old_size, t->tape, old_size);
        t->head += old_size;
    } else {
        /* Grow to the right: old contents stay in the left half. */
        memcpy(new_tape, t->tape, old_size);
    }

    free(t->tape);
    t->tape = new_tape;
    t->tape_size = new_size;
    return 0;
}

TaskStatus step(Task* t) {
    if (t->status != TASK_RUNNING) {
        return t->status;
    }

    const Machine* m = t->machine;
    char symbol = t->tape[t->head];
    Rules r = RULE(m, t->state, symbol);

    if (!r.defined) {
        /* Missing transition: reject, as in Sipser. */
        t->status = TASK_REJECT;
        return t->status;
    }

    /* Grow the tape first if the move would leave the buffer. */
    int new_head = t->head + r.move;
    if (new_head < 0 || new_head >= t->tape_size) {
        if (grow_tape(t, r.move) != 0) {
            t->status = TASK_LIMIT_REACHED;
            return t->status;
        }
    }

    t->tape[t->head] = r.write;
    t->head += r.move;
    t->state = r.next_state;
    t->steps++;
    check_halt(t);
    return t->status;
}

TaskStatus run_quantum(Task* t, long k) {
    for (long i = 0; i < k && t->status == TASK_RUNNING; i++) {
        step(t);
    }
    return t->status;
}

void task_print(const Task* t, FILE* out) {
    /* Print only the non-blank region plus the head position. */
    int lo = t->head;
    int hi = t->head;
    for (int i = 0; i < t->tape_size; i++) {
        if (t->tape[i] != t->machine->blank) {
            if (i < lo) lo = i;
            if (i > hi) hi = i;
        }
    }

    for (int i = lo; i <= hi; i++) {
        if (i == t->head) {
            fprintf(out, "[%c]", t->tape[i]);
        } else {
            fputc(t->tape[i], out);
        }
    }
    fprintf(out, "  state=%d steps=%ld\n", t->state, t->steps);
}