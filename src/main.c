/*
 * main.c - Command-line entry point.
 *
 * Run one machine:
 *   ./tmsim [-c STEP_CAP] [-t] [-i INPUT] MACHINE.tm
 *
 * Run a construction under a scheduling policy:
 *   ./tmsim --op union --policy {fifo|rr} [--quantum K] [--step-cap N]
 *           [--verbose] [--input W] M1.tm M2.tm
 *
 * INPUT is a string of 0s and 1s; leave it out for the empty string.
 */
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "construction.h"
#include "machine.h"
#include "scheduler.h"

#define DEFAULT_STEP_CAP 100000
#define DEFAULT_QUANTUM  10

static void usage(const char* prog) {
    fprintf(stderr,
            "Usage:\n"
            "  %s [-c STEP_CAP] [-t] [-i INPUT] MACHINE.tm\n"
            "  %s --op union --policy {fifo|rr} [--quantum K] [--step-cap N]\n"
            "     [--verbose] [--input W] M1.tm M2.tm\n",
            prog, prog);
}

/* Read a .tm file into m. Returns 0 on success, -1 on error. */
static int load_machine(const char* path, Machine* m) {
    FILE* file = fopen(path, "r");
    if (file == NULL) {
        perror(path);
        return -1;
    }
    int rc = read_tm(file, m);
    fclose(file);
    return rc;
}

/* Short name for a machine file: "machines/even_ones.tm" -> "even_ones". */
static void machine_name(const char* path, char* out, size_t size) {
    const char* base = strrchr(path, '/');
    base = (base != NULL) ? base + 1 : path;
    snprintf(out, size, "%s", base);
    char* dot = strrchr(out, '.');
    if (dot != NULL) {
        *dot = '\0';
    }
}

/* Run one machine on one input (optionally printing every step). */
static int run_single(const char* path, const char* input, long step_cap, int trace) {
    Machine m;
    if (load_machine(path, &m) != 0) {
        return EXIT_FAILURE;
    }
    Task t;
    if (task_init(&t, 0, &m, input) != 0) {
        machine_destroy(&m);
        return EXIT_FAILURE;
    }

    if (trace) {
        task_print(&t, stdout);
        while (t.status == TASK_RUNNING && t.steps < step_cap) {
            step(&t);
            task_print(&t, stdout);
        }
    } else {
        run_quantum(&t, step_cap);
    }

    /* Still running after the cap: we do not know if it would ever halt. */
    if (t.status == TASK_RUNNING) {
        t.status = TASK_LIMIT_REACHED;
    }

    printf("Input:  \"%s\"\n", input);
    printf("Result: %s after %ld steps\n", status_name(t.status), t.steps);

    task_destroy(&t);
    machine_destroy(&m);
    return EXIT_SUCCESS;
}

/* Print one row per task, then the overall answer. */
static void print_summary(const Scheduler* s, const Construction* c) {
    printf("\n%-4s %-28s %10s  %s\n", "Task", "Computation", "Steps", "Status");
    for (int i = 0; i < c->num_tasks; i++) {
        const Task* t = &c->tasks[i];
        printf("T%-3d %-28s %10ld  %s\n", t->id, c->labels[i], t->steps, status_name(t->status));
    }
    printf("\nResult: %s after %ld total steps (%ld rounds)\n",
           status_name(c->result), s->total_steps, s->rounds);
}

/* Run the union of two machines under the chosen policy. */
static int run_union(const char* path1, const char* path2, const char* input,
                     Policy policy, long quantum, long step_cap, int verbose) {
    Machine m1, m2;
    if (load_machine(path1, &m1) != 0) {
        return EXIT_FAILURE;
    }
    if (load_machine(path2, &m2) != 0) {
        machine_destroy(&m1);
        return EXIT_FAILURE;
    }

    char name1[LABEL_LEN], name2[LABEL_LEN];
    machine_name(path1, name1, sizeof(name1));
    machine_name(path2, name2, sizeof(name2));

    int rc = EXIT_FAILURE;
    Construction c;
    Scheduler s;
    if (construction_init_union(&c, &m1, name1, &m2, name2, input) != 0) {
        goto free_machines;
    }
    if (scheduler_init(&s, policy, quantum, step_cap, verbose) != 0) {
        goto free_construction;
    }

    printf("Operation: %s   Policy: %s", op_name(c.op), policy_name(policy));
    if (policy == POLICY_RR) {
        printf(" (quantum %ld)", quantum);
    }
    printf("   Step cap: %ld   Input: \"%s\"\n", step_cap, input);
    if (verbose) {
        printf("\n");
    }

    for (int i = 0; i < c.num_tasks; i++) {
        scheduler_add(&s, &c.tasks[i]);
    }
    scheduler_run(&s, &c);
    print_summary(&s, &c);
    rc = EXIT_SUCCESS;

    scheduler_destroy(&s);
free_construction:
    construction_destroy(&c);
free_machines:
    machine_destroy(&m1);
    machine_destroy(&m2);
    return rc;
}

int main(int argc, char** argv) {
    const char* op = NULL;  /* NULL = run a single machine */
    const char* input = "";
    Policy policy = POLICY_RR;
    long quantum = DEFAULT_QUANTUM;
    long step_cap = DEFAULT_STEP_CAP;
    int trace = 0;
    int verbose = 0;

    static struct option long_options[] = {
        {"op",       required_argument, 0, 'o'},
        {"policy",   required_argument, 0, 'p'},
        {"quantum",  required_argument, 0, 'q'},
        {"step-cap", required_argument, 0, 'c'},
        {"input",    required_argument, 0, 'i'},
        {"trace",    no_argument,       0, 't'},
        {"verbose",  no_argument,       0, 'v'},
        {0, 0, 0, 0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "o:p:q:c:i:tv", long_options, NULL)) != -1) {
        switch (opt) {
            case 'o':
                op = optarg;
                break;
            case 'p':
                if (parse_policy(optarg, &policy) != 0) {
                    fprintf(stderr, "Unknown policy '%s' (use fifo or rr)\n", optarg);
                    return EXIT_FAILURE;
                }
                break;
            case 'q':
                quantum = strtol(optarg, NULL, 10);
                break;
            case 'c':
                step_cap = strtol(optarg, NULL, 10);
                break;
            case 'i':
                input = optarg;
                break;
            case 't':
                trace = 1;
                break;
            case 'v':
                verbose = 1;
                break;
            default:
                usage(argv[0]);
                return EXIT_FAILURE;
        }
    }

    if (quantum <= 0 || step_cap <= 0) {
        fprintf(stderr, "Quantum and step cap must be positive\n");
        return EXIT_FAILURE;
    }

    int num_files = argc - optind;
    if (op == NULL) {
        if (num_files != 1) {
            usage(argv[0]);
            return EXIT_FAILURE;
        }
        return run_single(argv[optind], input, step_cap, trace);
    }
    if (strcmp(op, "union") == 0) {
        if (num_files != 2) {
            fprintf(stderr, "union needs two machine files\n");
            return EXIT_FAILURE;
        }
        return run_union(argv[optind], argv[optind + 1], input,
                         policy, quantum, step_cap, verbose);
    }

    fprintf(stderr, "Unknown operation '%s'\n", op);
    usage(argv[0]);
    return EXIT_FAILURE;
}