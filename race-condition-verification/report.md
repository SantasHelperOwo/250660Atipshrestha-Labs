# Class Task: Race Condition Verification

## Introduction

A race condition happens when two or more threads read and modify the same shared data at the same time without synchronization. Because the operating system scheduler can pause one thread and switch to another at any point, the final output depends on thread timing rather than just the code itself. I compiled and ran two small C programs using POSIX threads (`pthreads`) in Ubuntu on WSL with no mutexes or locks. The first program simulates concurrent deposits and withdrawals on a shared `bank_balance`, and the second simulates three threads writing tags into a shared `log_buffer`.

## Question 1: The Bank Account Race Condition

### Source code

The program in [`src/q1_bank_race.c`](src/q1_bank_race.c) initializes global `bank_balance` to `1000` and spawns two threads: a depositor adding `10` for 100,000 iterations and a withdrawer subtracting `10` for 100,000 iterations. After joining both threads with `pthread_join()`, `main()` prints the initial balance, expected final balance, and actual `bank_balance`.

![Source code for q1_bank_race.c](screenshots/01-q1-code.png)

### Commands and observed results

From `race-condition-verification/src`, I compiled `q1_bank_race.c` with `-O0` and `-pthread` and ran it five consecutive times:

```sh
gcc -O0 -Wall -Wextra -std=c11 -pthread q1_bank_race.c -o q1_bank_race && ./q1_bank_race
```

The compiler produced no warnings (see [01-build.txt](outputs/01-build.txt) and [00-environment.txt](outputs/00-environment.txt)). The raw run outputs are recorded in [02-q1-five-runs.txt](outputs/02-q1-five-runs.txt).

![Five consecutive runs of q1_bank_race](screenshots/02-q1-five-runs.png)

| Run # | Expected Balance | Actual Final Balance | Difference |
| --- | --- | --- | --- |
| 1 | 1000 | -980860 | -981860 |
| 2 | 1000 | -703060 | -704060 |
| 3 | 1000 | 262670 | +261670 |
| 4 | 1000 | 621560 | +620560 |
| 5 | 1000 | -324940 | -325940 |

### Observation

Since 100,000 deposits of 10 and 100,000 withdrawals of 10 should cancel each other out, the balance should finish at 1000 every time. In practice, none of the five runs hit 1000: they returned `-980860`, `-703060`, `262670`, `621560`, and `-324940`. Because both threads changed the same global `bank_balance` variable with no lock, each addition and subtraction was broken into separate read, modify, and write steps. Whenever the scheduler interrupted one thread between those steps, the other thread worked on an outdated value and one of the updates got overwritten, producing large positive or negative swings. All five outputs still end in `0` because every individual update added or subtracted `10`.

## Question 2: The Shared Log Buffer Corruption

### Source code

The program in [`src/q2_log_race.c`](src/q2_log_race.c) declares a zero-initialized global array `char log_buffer[50]` and counter `int log_index = 0`. Three threads tagged `'A'`, `'B'`, and `'C'` each loop 5 times, reading `log_index` into local variable `pos`, writing their tag to `log_buffer[pos]`, and incrementing `log_index` by 1.

![Source code for q2_log_race.c](screenshots/03-q2-plain-code.png)

### Commands and observed results

From `race-condition-verification/src`, I compiled `q2_log_race.c` with no warnings and ran it three times:

```sh
gcc -O0 -Wall -Wextra -std=c11 -pthread q2_log_race.c -o q2_log_race && ./q2_log_race
```

The outputs are saved in [03-q2-plain-runs.txt](outputs/03-q2-plain-runs.txt).

![Three runs of q2_log_race](screenshots/04-q2-plain-runs.png)

### Delay variant (`q2_log_race_delay.c`)

In the three initial runs of `q2_log_race`, each thread finished its 5 iterations so quickly that the CPU rarely overlapped two threads inside the loop. Every run printed 15 characters and `log_index: 15`, though Run 3 changed the thread order to `AAAAACCCCCBBBBB`. To expose the overwrite bug reliably, [`src/q2_log_race_delay.c`](src/q2_log_race_delay.c) adds a single 1 ms `nanosleep()` pause right between reading `pos = log_index;` and writing to `log_buffer[pos]`. That short pause widens the gap where two or three threads read the same `log_index` within the same millisecond before any of them updates the buffer or counter.

![Source code for q2_log_race_delay.c](screenshots/05-q2-delay-code.png)

```sh
gcc -O0 -Wall -Wextra -std=c11 -pthread q2_log_race_delay.c -o q2_log_race_delay && ./q2_log_race_delay
```

The outputs from three runs of the delay variant are saved in [04-q2-delay-runs.txt](outputs/04-q2-delay-runs.txt).

![Three runs of q2_log_race_delay](screenshots/06-q2-delay-runs.png)

| Program / Run # | Log Buffer Output | Final `log_index` | Expected | Missing / Overwritten |
| --- | --- | --- | --- | --- |
| `q2_log_race` Run 1 | `AAAAABBBBBCCCCC` | 15 | 15 | 0 |
| `q2_log_race` Run 2 | `AAAAABBBBBCCCCC` | 15 | 15 | 0 |
| `q2_log_race` Run 3 | `AAAAACCCCCBBBBB` | 15 | 15 | 0 |
| `q2_log_race_delay` Run 1 | `CABCABCABCABC` | 15 | 15 | 2 |
| `q2_log_race_delay` Run 2 | `CABCACBACBBAC` | 15 | 15 | 2 |
| `q2_log_race_delay` Run 3 | `CABCBACBACBAC` | 15 | 15 | 2 |

### Observation

In `q2_log_race`, all three runs recorded 15 characters with no overwritten slots, and the only visible effect of scheduling was Thread C running before Thread B in Run 3 (`AAAAACCCCCBBBBB`). Once the 1 ms pause was added in `q2_log_race_delay`, every run lost 2 entries: all three buffers printed only 13 characters (`CABCABCABCABC`, `CABCACBACBBAC`, and `CABCBACBACBAC`). Counting the tags shows 5 `'C'` characters, 4 `'A'` characters, and 4 `'B'` characters in each run. At the start, all three threads read `pos = 0` before sleeping, so when they woke up they all wrote into `log_buffer[0]` and `'C'` overwrote both `'A'` and `'B'`. Because each thread still executed `log_index = log_index + 1;` slightly apart after waking, `log_index` reached 15 even though slots 13 and 14 stayed empty null bytes (and in other runs where two increments collide, `log_index` itself can end below 15).

## Discussion questions

### 1. Why `fork()` avoids these race conditions compared to `pthread_create()`

As stated in Lecture 13, threads inside the same process share the data section, code section, heap, and OS resources, while each thread gets its own private stack. Global variables like `bank_balance`, `log_buffer`, and `log_index` live in that shared data section, so both threads in Question 1 and all three threads in Question 2 read and overwrite the exact same memory addresses.

By contrast, Lecture 9 explains that `fork()` creates a separate child process with its own isolated address space. Even though modern Linux systems start child pages as shared read-only mappings using Copy-on-Write (COW), the moment either the parent or the child tries to write to `bank_balance`, `log_buffer`, or `log_index`, the OS allocates a private copy of that page for the writing process. Because the parent and child no longer write to the same physical memory, neither process can corrupt the other's copy, so these race conditions do not happen with `fork()` unless shared memory or another IPC mechanism is set up on purpose.

![Memory layout comparison of pthread_create() and fork()](screenshots/07-diagram-fork-vs-threads.png)

### 2. Three CPU steps of `bank_balance++`, context switch error, and registers

In C, an update like `bank_balance++` (and likewise `bank_balance += 10` or `bank_balance = bank_balance + 10` in Question 1) looks like one line of code, but the CPU usually breaks it into three non-atomic machine steps:

1. **Load (Read):** Copy the current value of `bank_balance` from the shared data section in RAM into a CPU register.
2. **Modify (Add/Subtract):** Perform the arithmetic inside the CPU register (for example, adding 10 or subtracting 10).
3. **Store (Write):** Write the updated register value back to `bank_balance` in memory.

A context switch between any of those steps creates a mathematical error. Suppose `bank_balance` starts at `1000`. Thread A loads `1000` into its register and adds `10` to get `1010`, but before Thread A can store `1010` back, the OS pauses it and switches to Thread B. Thread B loads the still-unchanged `1000` from memory, subtracts `10` to get `990`, and stores `990` into `bank_balance`. When the OS switches back to Thread A, Thread A writes its saved register value of `1010` to memory, wiping out Thread B's withdrawal. After one deposit and one withdrawal, the balance is `1010` instead of `1000`.

![Read-modify-write interleaving causing a lost update](screenshots/08-diagram-rmw-race.png)

This also clears up what Lecture 13 means when it notes that threads share the same registers. Threads running on the same CPU core time-share the same physical hardware registers, not a single permanent copy of a variable. During each context switch, the OS saves the paused thread's register values in its thread control block and restores the next thread's values. So when Thread A resumes, its register no longer holds the fresh value written by Thread B; it holds the stale snapshot of the shared data-section variable (`1010`), and storing that stale register value back to memory overwrites Thread B's update.

## Conclusion

Both experiments showed how unsynchronized access to shared global variables produces unpredictable results. In Question 1, concurrent deposits and withdrawals on `bank_balance` never landed on the expected `1000` across five runs, swinging from `-980860` to `621560` because read, modify, and write steps overlapped. In Question 2, the unpaused `q2_log_race` program shifted thread order on Run 3, and the 1 ms pause in `q2_log_race_delay` caused 2 overwritten entries in every run, leaving 13 characters in `log_buffer` while `log_index` still climbed to `15`. Unlike `fork()`, which isolates parent and child memory, threads share the data section and time-share CPU registers whose saved states can hold stale values across context switches. Protecting these critical sections with synchronization tools such as POSIX mutex locks (`pthread_mutex_lock` and `pthread_mutex_unlock`) prevents overlapping updates and keeps shared data consistent.
