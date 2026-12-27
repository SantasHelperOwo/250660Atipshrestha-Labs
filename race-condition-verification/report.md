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

Since 100,000 deposits of 10 and 100,000 withdrawals of 10 should cancel each other out, the balance should finish at 1000 every time. In practice, none of the five runs hit 1000. The final balances were `-980860`, `-703060`, `262670`, `621560`, and `-324940`. Because both threads changed the same global `bank_balance` variable with no lock, each addition and subtraction was broken into separate read, modify, and write steps. Whenever the scheduler interrupted one thread between those steps, the other thread worked on an outdated value and one of the updates got overwritten, producing large positive or negative swings. All five outputs still end in `0` because every individual update added or subtracted `10`.

## Question 2: The Shared Log Buffer Corruption

### Source code

The printed brief mentions 5 iterations per thread, which often finishes cleanly on fast CPUs. To reliably trigger visible corruption during class testing, [`src/q2_log_race.c`](src/q2_log_race.c) runs 1000 iterations in each of the three threads tagged `'A'`, `'B'`, and `'C'` (3000 total writes attempted) into the 50-byte zero-initialized global array `char log_buffer[50]` with no lock. It intentionally omits a manual null terminator write at `log_buffer[log_index]` because `log_index` grows past 49.

![Source code for q2_log_race.c (1000 iterations per thread)](screenshots/03-q2-plain-code.png)

### Commands and observed results

From `race-condition-verification/src`, I compiled `q2_log_race.c` with 0 errors and 0 warnings and ran it three times with `timeout 5`:

```sh
gcc -O0 -Wall -Wextra -std=c11 -pthread q2_log_race.c -o q2_log_race && ./q2_log_race
```

The outputs and raw byte notes are saved in [03-q2-plain-runs.txt](outputs/03-q2-plain-runs.txt).

![Three runs of overloaded q2_log_race](screenshots/04-q2-plain-runs.png)

### Delay variant comparison (`q2_log_race_delay.c`, 5 iterations per thread)

For comparison with the printed 5-iteration brief, [`src/q2_log_race_delay.c`](src/q2_log_race_delay.c) keeps 5 iterations per thread (15 expected entries) and adds a single 1 ms `nanosleep()` pause right between reading `pos = log_index;` and writing to `log_buffer[pos]`. That short pause forces multiple threads to read the same `log_index` inside the same millisecond without overflowing the 50-byte buffer.

![Source code for q2_log_race_delay.c (5-iteration brief comparison)](screenshots/05-q2-delay-code.png)

```sh
gcc -O0 -Wall -Wextra -std=c11 -pthread q2_log_race_delay.c -o q2_log_race_delay && ./q2_log_race_delay
```

The outputs from three runs of the 5-iteration delay variant are saved in [04-q2-delay-runs.txt](outputs/04-q2-delay-runs.txt).

![Three runs of q2_log_race_delay (5-iteration comparison)](screenshots/06-q2-delay-runs.png)

| Program / Run # | Log Buffer Output | Final `log_index` | Attempted / Expected | Notes |
| --- | --- | --- | --- | --- |
| `q2_log_race` Run 1 | `52x 'A' + 0xc5 0x0b` | 3013 | 3000 | Overflowed; no `'B'`/`'C'` in first 50 B |
| `q2_log_race` Run 2 | `52x 'A' + 0xc5 0x0b` | 3013 | 3000 | Overflowed; no `'B'`/`'C'` in first 50 B |
| `q2_log_race` Run 3 | `52x 'A' + 0xc5 0x0b` | 3013 | 3000 | Overflowed; no `'B'`/`'C'` in first 50 B |
| `q2_log_race_delay` Run 1 | `CABCABCABCABC` | 15 | 15 (brief) | 13 chars; 2 lost at slot 0 |
| `q2_log_race_delay` Run 2 | `CABCACBACBBAC` | 15 | 15 (brief) | 13 chars; 2 lost at slot 0 |
| `q2_log_race_delay` Run 3 | `CABCBACBACBAC` | 15 | 15 (brief) | 13 chars; 2 lost at slot 0 |

### Observation

The overloaded 1000-iteration runs of `q2_log_race` show two problems happening together: a thread race condition and a buffer overflow. First, because of the race condition in thread scheduling, Thread A started writing before Threads B and C and filled all 50 slots of `log_buffer` with `'A'` characters; in general, unsynchronized updates to `log_index` also let threads read stale values, overwrite each other, or lose increments. Second, attempting 3000 writes into a 50-byte array overflowed past index 49 into adjacent `.bss` memory. Checking the compiled binary's symbol addresses shows `log_buffer` at `0x4040` (50 bytes), two padding bytes at indices 50 and 51, and `log_index` at `0x4074` (offset +52). When the loop wrote `'A'` (ASCII `0x41`, decimal 65) into `log_buffer[52]`, it overwrote the low byte of `log_index` from 52 to 65 (+13), pushing the final count from 3000 up to 3013 (`0x00000bc5`). With no null terminator inside the first 50 bytes, `printf("%s")` printed 52 `'A'` characters followed by the raw bytes `0xc5 0x0b` (rendered as replacement characters in the terminal) before stopping at the zero high byte. All three runs exited with code 0, though writing out of bounds like this can also corrupt other variables or cause a segmentation fault.

In the brief-aligned 5-iteration `q2_log_race_delay` comparison, every run avoided overflow and still lost 2 entries: each printed buffer held 13 characters (five `'C'`, four `'A'`, and four `'B'`) because all three threads read `pos = 0` before sleeping and `'C'` overwrote both `'A'` and `'B'` in `log_buffer[0]`, while `log_index` still reached 15.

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

Both experiments showed how unsynchronized access to shared global variables produces unpredictable results. In Question 1, concurrent deposits and withdrawals on `bank_balance` never landed on the expected `1000` across five runs, swinging from `-980860` to `621560` because read, modify, and write steps overlapped. In Question 2, overloading `q2_log_race` with 1000 iterations per thread against a 50-byte buffer triggered both a scheduling race and a buffer overflow: every run filled the first 52 bytes with `'A'`, corrupted `log_index` in adjacent memory so it ended at `3013` instead of `3000`, and printed trailing raw bytes (`0xc5 0x0b`), while the brief-aligned 5-iteration `q2_log_race_delay` comparison lost 2 entries per run without overflowing. Unlike `fork()`, which isolates parent and child memory, threads share the data section and time-share CPU registers whose saved states can hold stale values across context switches. Protecting critical sections with synchronization tools such as POSIX mutex locks (`pthread_mutex_lock` and `pthread_mutex_unlock`) and adding bounds checks keeps shared data consistent and safe.
