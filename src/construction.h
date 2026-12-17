#pragma once

#include "machine.h"

/*
 * construction.h - A construction combines several Tasks into one answer.
 *
 * The scheduler only decides which task runs next. The construction decides
 * when the overall answer is known (e.g., union accepts as soon as one task
 * accepts) and cancels the tasks that are no longer needed.
 */

typedef enum {
    OP_UNION  /* accept iff M1(w) or M2(w) accepts */
} OpType;

/* Longest label shown for a task, e.g. "starts_with_1(0110)". */
#define LABEL_LEN 64

typedef struct Construction {
    OpType op;
    const char* input;

    int num_tasks;
    Task* tasks;                    /* array of num_tasks tasks */
    char (*labels)[LABEL_LEN];      /* one printable label per task */

    int num_finished;               /* tasks no longer RUNNING */
    int num_rejected;
    TaskStatus result;              /* TASK_RUNNING until the answer is known */
} Construction;

/*
 * Set up the union of m1 and m2 on input: one task M1(w) and one task M2(w).
 * name1 and name2 are used in labels. Returns 0 on success, -1 on error.
 */
int construction_init_union(Construction* c,
                            const Machine* m1, const char* name1,
                            const Machine* m2, const char* name2,
                            const char* input);

/*
 * Called by the scheduler when task t stops running (accept, reject, or
 * limit reached). Updates c->result and cancels tasks that are not needed.
 */
void construction_on_halt(Construction* c, Task* t);

/*
 * Called once the scheduler stops. If no answer is known yet, the result is
 * LIMIT_REACHED, and tasks still running are marked LIMIT_REACHED too.
 */
void construction_finish(Construction* c);

/* Free the tasks and labels owned by c. */
void construction_destroy(Construction* c);

/* Name of an operation for printing, e.g. "union". */
const char* op_name(OpType op);