#include "scheduler.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define QUEUE_INIT 16

/* ---------- Ready queue (circular array) ---------- */

static int queue_init(ReadyQueue* q) {
    q->items = malloc(QUEUE_INIT * sizeof(Task*));
    if (q->items == NULL) {
        perror("queue_init: malloc");
        return -1;
    }
    q->capacity = QUEUE_INIT;
    q->head = 0;
    q->count = 0;
    return 0;
}

/* Double the capacity, copying elements so the front is at index 0. */
static int queue_grow(ReadyQueue* q) {
    int new_capacity = q->capacity * 2;
    Task** new_items = malloc(new_capacity * sizeof(Task*));
    if (new_items == NULL) {
        perror("queue_grow: malloc");
        return -1;
    }
    for (int i = 0; i < q->count; i++) {
        new_items[i] = q->items[(q->head + i) % q->capacity];
    }
    free(q->items);
    q->items = new_items;
    q->capacity = new_capacity;
    q->head = 0;
    return 0;
}

static int queue_push(ReadyQueue* q, Task* t) {
    if (q->count == q->capacity && queue_grow(q) != 0) {
        return -1;
    }
    q->items[(q->head + q->count) % q->capacity] = t;
    q->count++;
    return 0;
}

/* Remove and return the front task. The queue must not be empty. */
static Task* queue_pop(ReadyQueue* q) {
    Task* t = q->items[q->head];
    q->head = (q->head + 1) % q->capacity;
    q->count--;
    return t;
}

/* ---------- Policies ---------- */

const char* policy_name(Policy p) {
    switch (p) {
        case POLICY_FIFO: return "fifo";
        case POLICY_RR:   return "rr";
        default:          return "unknown";
    }
}

int parse_policy(const char* name, Policy* p) {
    if (strcmp(name, "fifo") == 0) {
        *p = POLICY_FIFO;
    } else if (strcmp(name, "rr") == 0) {
        *p = POLICY_RR;
    } else {
        return -1;
    }
    return 0;
}

/* ---------- Scheduler ---------- */

int scheduler_init(Scheduler* s, Policy policy, long quantum, long step_cap, int verbose) {
    s->policy = policy;
    s->quantum = quantum;
    s->step_cap = step_cap;
    s->total_steps = 0;
    s->rounds = 0;
    s->verbose = verbose;
    return queue_init(&s->queue);
}

int scheduler_add(Scheduler* s, Task* t) {
    return queue_push(&s->queue, t);
}

/* How many steps the next task may run in this turn. */
static long next_quantum(const Scheduler* s) {
    long budget = s->step_cap - s->total_steps;
    if (s->policy == POLICY_FIFO) {
        /* FIFO never preempts: the task may use everything that is left. */
        return budget;
    }
    return (s->quantum < budget) ? s->quantum : budget;
}

void scheduler_run(Scheduler* s, Construction* c) {
    while (c->result == TASK_RUNNING
           && s->queue.count > 0
           && s->total_steps < s->step_cap) {
        Task* t = queue_pop(&s->queue);

        /* A task cancelled while waiting is simply dropped. */
        if (t->status == TASK_CANCELLED) {
            continue;
        }

        long before = t->steps;
        run_quantum(t, next_quantum(s));
        long ran = t->steps - before;
        s->total_steps += ran;
        s->rounds++;

        if (s->verbose) {
            printf("round %-4ld T%d %-24s ran %6ld steps -> %s\n",
                   s->rounds, t->id, c->labels[t->id], ran, status_name(t->status));
        }

        if (t->status == TASK_RUNNING) {
            /* Preempted: back of the line. */
            if (queue_push(&s->queue, t) != 0) {
                t->status = TASK_LIMIT_REACHED;  /* out of memory: give up on it */
                construction_on_halt(c, t);
            }
        } else {
            /* Halted (or hit the tape cap): let the construction decide. */
            construction_on_halt(c, t);
        }
    }
    construction_finish(c);
}

void scheduler_destroy(Scheduler* s) {
    free(s->queue.items);
    s->queue.items = NULL;
}