#pragma once

#include "construction.h"
#include "machine.h"

/*
 * scheduler.h - Our own CPU scheduler over Turing machine tasks.
 *
 * Tasks wait in a ready queue. The scheduler repeatedly takes a task, runs it
 * for one quantum of steps, and puts it back if it has not halted. This
 * interleaving is dovetailing.
 */

typedef enum {
    POLICY_FIFO,  /* run each task until it halts: gets stuck on a looping task */
    POLICY_RR     /* round robin: each task runs one quantum, then goes to the back */
} Policy;

/* FIFO queue of task pointers, stored in a circular array that grows. */
typedef struct {
    Task** items;
    int capacity;
    int head;    /* index of the front element */
    int count;   /* number of elements */
} ReadyQueue;

typedef struct {
    Policy policy;
    long quantum;      /* steps per turn (RR only) */
    long step_cap;     /* total steps over all tasks before we give up */
    long total_steps;  /* steps executed so far, over all tasks */
    long rounds;       /* number of turns given out */
    int verbose;       /* print one line per turn */
    ReadyQueue queue;
} Scheduler;

/* Returns 0 on success, -1 on error. */
int scheduler_init(Scheduler* s, Policy policy, long quantum, long step_cap, int verbose);

/* Put task t at the back of the ready queue. Returns 0 on success. */
int scheduler_add(Scheduler* s, Task* t);

/*
 * Run tasks until the construction knows its answer, the queue is empty, or
 * the step cap is reached. Then calls construction_finish(c).
 */
void scheduler_run(Scheduler* s, Construction* c);

void scheduler_destroy(Scheduler* s);

/* "fifo" / "rr" <-> Policy. parse_policy returns 0 on success, -1 if unknown. */
const char* policy_name(Policy p);
int parse_policy(const char* name, Policy* p);