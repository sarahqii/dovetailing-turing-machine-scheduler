/*
 * main.c - Run one Turing machine on one input.
 *
 * Usage: ./tmsim [-c STEP_CAP] [-t] MACHINE.tm [INPUT]
 *   -c STEP_CAP  stop after this many steps (default 100000)
 *   -t           trace: print the tape after every step
 *   INPUT        a string of 0s and 1s; omit it for the empty string
 *
 * Example: ./tmsim machines/even_ones.tm 0110
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "machine.h"

#define DEFAULT_STEP_CAP 100000

static void usage(const char* prog) {
    fprintf(stderr, "Usage: %s [-c STEP_CAP] [-t] MACHINE.tm [INPUT]\n", prog);
}

int main(int argc, char** argv) {
    long step_cap = DEFAULT_STEP_CAP;
    int trace = 0;

    int opt;
    while ((opt = getopt(argc, argv, "c:t")) != -1) {
        switch (opt) {
            case 'c':
                step_cap = strtol(optarg, NULL, 10);
                if (step_cap <= 0) {
                    fprintf(stderr, "Step cap must be positive\n");
                    return EXIT_FAILURE;
                }
                break;
            case 't':
                trace = 1;
                break;
            default:
                usage(argv[0]);
                return EXIT_FAILURE;
        }
    }

    /* Remaining arguments: the machine file, then an optional input. */
    if (optind >= argc || argc - optind > 2) {
        usage(argv[0]);
        return EXIT_FAILURE;
    }
    const char* path = argv[optind];
    const char* input = (optind + 1 < argc) ? argv[optind + 1] : "";

    FILE* file = fopen(path, "r");
    if (file == NULL) {
        perror(path);
        return EXIT_FAILURE;
    }
    Machine m;
    int rc = read_tm(file, &m);
    fclose(file);
    if (rc != 0) {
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