# Worklog

Running notes on what was done, why, and what is next. Newest entries go at the top.

---

## 2026-12-16 — Sarah (branch `sarah`)

**Summary:** Reorganized the repo, rewrote the TM core (`Machine`/`Task` split, `step()`, `run_quantum()`), finished the `.tm` parser, added four test machines, a Makefile, and a command-line runner. Everything builds and every machine passes an exhaustive test. Not merged into `main` yet.

### Repository layout (new)

```
src/
  machine.h      types + all function declarations
  machine.c      Task setup, step(), run_quantum(), tape growth
  parser.c       reads .tm files (renamed from translator.c)
  main.c         runs one machine from the command line
machines/        four test machines (*.tm)
Makefile
WORKLOG.md
README.md, LICENSE, .gitignore
```

The old `machine.h`, `machine.c`, and `translator.c` in the repo root were removed.

### Changes

**1. `machine.h`: split `Machine` from `Task`**

The old `Machine` struct mixed the machine's description (`rules`) with its run state (`state`, `head`, `config`). That does not work for us: concatenation runs 2(n+1) computations but only uses 2 machines, and the Busy Beaver search runs millions of computations. Each computation would need its own copy of the whole rule table.

Now:
- `Machine` = the static description: `num_states`, `start`, `accept`, `reject`, `blank`, and the rule table. Read-only, shared.
- `Task` = one running computation of a `Machine` on one input: `state`, `tape`, `tape_size`, `head`, `steps`, `status`. This is our "process" (it plays the role of a PCB), and a context switch just means a worker picks up a different `Task`.

We kept the original names `Rules` and `defined`. Also added:
- `TaskStatus` enum: `RUNNING`, `ACCEPT`, `REJECT`, `LIMIT_REACHED`, `CANCELLED`
- `RULE(m, q, c)` macro: looks up the rule for (state, symbol) in a flat array (`rules[q * 3 + sym_index(c)]`), so each step is one table lookup
- `status_name()` for printing

**2. `machine.c`: running a machine**

- `task_init()` validates the input (only `0`/`1`), allocates the tape, puts the head on the first input symbol.
- `step()` does one transition. A missing rule means reject.
- `run_quantum(t, k)` runs at most `k` steps and stops early if the task halts. This is the interface the scheduler will call.
- The tape is two-way infinite. It is stored as a buffer that doubles when the head walks off either end (walking off the left end shifts the contents right). Past `TAPE_CAP` (2^20 cells) the task becomes `LIMIT_REACHED`.
- `task_print()` prints the tape with the head in brackets, for debugging.

Bug found with AddressSanitizer: the first version moved the head before checking whether the tape could grow, so at the tape cap the head pointed outside the buffer. Fixed by checking first, then writing and moving.

**3. `parser.c` (was `translator.c`)**

Fixed in the original code:
- `strtol(line)` was missing two arguments and `<stdlib.h>` (undefined behavior; a hard compile error once the header is included)
- a `NULL` file printed an error but kept going and would crash in `getline`
- `getline`'s return value was not checked, and `line` was never freed
- `read_tm` now returns `int` (0 = success, -1 = error)

The parser skips comments (`#`) and blank lines, checks every state number and symbol, rejects duplicate rules, and prints the line number of any error.

**4. `.tm` file format [review]**

This is different from the format in the planning log (`states: q0 q1 ...`). States are numbers, which makes parsing much simpler:

```
states 4          # number of states, must come first
start 0
accept 2
reject 3          # optional (some machines never reject)
blank _           # optional, default _ (Busy Beaver machines use 0)
# state read write move next
0 1 1 R 1
```

**5. Four test machines (`machines/`)**

| Machine | Accepts | On other strings |
|---|---|---|
| `even_ones.tm` | an even number of 1s | rejects (always halts) |
| `starts_with_1.tm` | strings starting with 1 | **loops forever** (starts with 0, or empty) |
| `ends_with_0.tm` | strings ending with 0 | **loops forever** (ends with 1, or empty) |
| `zeros_then_ones.tm` | 0ⁿ1ⁿ, n ≥ 0 | rejects (always halts) |

Why these four: two deciders (always halt) and two recognizers that loop. Without looping machines, FIFO and dovetailing give identical answers and the project shows nothing. The two looping machines bounce between two cells forever instead of running right, so their tape never grows.

`zeros_then_ones` erases the first 0 and the last 1, then repeats on what is left. Its language is not regular, which shows that a TM can do more than a DFA.

**6. `main.c` and `Makefile`**

```sh
make                                          # builds ./tmsim
./tmsim machines/even_ones.tm 0110            # ACCEPT after 5 steps
./tmsim machines/starts_with_1.tm 0110        # LIMIT_REACHED after 100000 steps
./tmsim -t machines/zeros_then_ones.tm 0011   # -t prints the tape after every step
./tmsim -c 500 machines/ends_with_0.tm 01     # -c sets the step cap
make clean
```

If a machine is still running at the step cap, the result is `LIMIT_REACHED`, never `REJECT`.

**7. README and `.gitignore`**

The README now has Requirements, Usage, Test Machines, and the file format. `.gitignore` now also ignores the `tmsim` executable (`.o` files were already ignored).

### Testing

- Each machine was run on **every** string over {0,1} of length ≤ 12 (8191 strings per machine) and compared with a plain C function that computes the right answer (e.g., count the 1s). **0 mismatches.** Members must give `ACCEPT`; non-members must give `REJECT` (deciders) or still be running after 100,000 steps (looping machines).
- All tests were run with AddressSanitizer and UndefinedBehaviorSanitizer.
- Built and run with `make` on Mac.

### Next

Single-threaded scheduler: ready queue, FIFO and RR policies, and the union construction. Goal: on the same union, FIFO gets stuck and RR accepts.