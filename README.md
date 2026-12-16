# Dovetailing Turing Machine Scheduler

**Course Project:** This project is developed as the final project for CSC-213: Operating Systems (Fall 2026, Grinnell College).

**Authors:** Sarah Qi & David Lee

## Overview

A Turing machine scheduler in C that uses dovetailing to run many machines concurrently, for computations that may never halt. A Turing machine on an input can accept, reject, or loop forever, so running machines one after another can get stuck. Dovetailing interleaves the computations a few steps at a time, so any computation that halts eventually finishes. This is essentially preemptive CPU scheduling: a small operating system whose processes are Turing machines.

The project demonstrates:

- **Closure properties of recognizable languages:** intersection, union, concatenation, and Kleene star.
- **A Busy Beaver search:** running every 2-state and 3-state, 2-symbol Turing machine on a blank tape.

It also draws on CSC-341: Automata, Formal Languages, and Computational Complexity.

*Status: in development.*

## Requirements

- A C compiler (gcc or clang) and `make`

## Usage

### Build and clean

```sh
make
```

This compiles the executable `tmsim`. To remove generated files:

```sh
make clean
```

### Run one Turing machine

```sh
./tmsim [-c STEP_CAP] [-t] MACHINE.tm [INPUT]
```

- `MACHINE.tm`: Path to a Turing machine description file.
- `INPUT`: A string of 0s and 1s. Omit it for the empty string.
- `-c STEP_CAP`: Stop after this many steps (default 100000). A machine still running at the cap is reported as `LIMIT_REACHED`, meaning the result is unknown.
- `-t`: Trace mode. Prints the tape after every step, with the head in brackets.

The result is `ACCEPT`, `REJECT`, or `LIMIT_REACHED`.

### Example usage

```sh
./tmsim machines/even_ones.tm 0110        # ACCEPT after 5 steps
./tmsim machines/starts_with_1.tm 0110    # LIMIT_REACHED: this machine loops on inputs starting with 0
./tmsim -t machines/zeros_then_ones.tm 0011
```

## Test Machines

The `machines/` folder contains four small machines over the input alphabet {0, 1} and tape alphabet {0, 1, _}:

| Machine | Language | Halts on every input? |
|---|---|---|
| `even_ones.tm` | strings with an even number of 1s | yes |
| `starts_with_1.tm` | strings that start with 1 | no: loops on strings starting with 0 and on the empty string |
| `ends_with_0.tm` | strings that end with 0 | no: loops on strings ending with 1 and on the empty string |
| `zeros_then_ones.tm` | 0ⁿ1ⁿ for n ≥ 0 | yes |

### Machine file format

One item per line; `#` starts a comment. States are numbered from 0.

```
states 4          # number of states
start 0
accept 2
reject 3          # optional
blank _           # optional; default _
# state read write move next
0 1 1 R 1
```

A (state, symbol) pair with no rule makes the machine reject.

## License

This project is licensed under the [MIT License](LICENSE).