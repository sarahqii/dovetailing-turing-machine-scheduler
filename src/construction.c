#include "construction.h"

#include <stdio.h>
#include <stdlib.h>

const char* op_name(OpType op) {
    switch (op) {
        case OP_UNION: return "union";
        default:       return "unknown";
    }
}

/* Allocate space for n tasks and their labels. Returns 0 on success. */
static int alloc_tasks(Construction* c, int n) {
    c->tasks = calloc(n, sizeof(Task));
    c->labels = calloc(n, sizeof(*c->labels));
    if (c->tasks == NULL || c->labels == NULL) {
        perror("construction: calloc");
        free(c->tasks);
        free(c->labels);
        return -1;
    }
    c->num_tasks = 0;
    return 0;
}

/* Add one task running m on input, with a label like "name(input)". */
static int add_task(Construction* c, const Machine* m, const char* name, const char* input) {
    int i = c->num_tasks;
    if (task_init(&c->tasks[i], i, m, input) != 0) {
        return -1;
    }
    snprintf(c->labels[i], LABEL_LEN, "%s(%s)", name, input);
    c->num_tasks++;

    /* A machine whose start state is already halting is finished right away;
     * the scheduler reports it through construction_on_halt when it is run. */
    return 0;
}

int construction_init_union(Construction* c,
                            const Machine* m1, const char* name1,
                            const Machine* m2, const char* name2,
                            const char* input) {
    c->op = OP_UNION;
    c->input = input;
    c->num_finished = 0;
    c->num_rejected = 0;
    c->result = TASK_RUNNING;

    if (alloc_tasks(c, 2) != 0) {
        return -1;
    }
    if (add_task(c, m1, name1, input) != 0 || add_task(c, m2, name2, input) != 0) {
        construction_destroy(c);
        return -1;
    }
    return 0;
}

/* Cancel every task that is still running. */
static void cancel_running(Construction* c) {
    for (int i = 0; i < c->num_tasks; i++) {
        if (c->tasks[i].status == TASK_RUNNING) {
            c->tasks[i].status = TASK_CANCELLED;
        }
    }
}

void construction_on_halt(Construction* c, Task* t) {
    if (c->result != TASK_RUNNING) {
        return;  /* answer already known */
    }
    c->num_finished++;
    if (t->status == TASK_REJECT) {
        c->num_rejected++;
    }

    switch (c->op) {
        case OP_UNION:
            if (t->status == TASK_ACCEPT) {
                /* One accept is enough: the other task is not needed. */
                c->result = TASK_ACCEPT;
                cancel_running(c);
            } else if (c->num_rejected == c->num_tasks) {
                c->result = TASK_REJECT;
            } else if (c->num_finished == c->num_tasks) {
                /* All stopped, none accepted, at least one hit a cap. */
                c->result = TASK_LIMIT_REACHED;
            }
            break;
    }
}

void construction_finish(Construction* c) {
    for (int i = 0; i < c->num_tasks; i++) {
        if (c->tasks[i].status == TASK_RUNNING) {
            c->tasks[i].status = TASK_LIMIT_REACHED;
        }
    }
    if (c->result == TASK_RUNNING) {
        c->result = TASK_LIMIT_REACHED;
    }
}

void construction_destroy(Construction* c) {
    for (int i = 0; i < c->num_tasks; i++) {
        task_destroy(&c->tasks[i]);
    }
    free(c->tasks);
    free(c->labels);
    c->tasks = NULL;
    c->labels = NULL;
    c->num_tasks = 0;
}