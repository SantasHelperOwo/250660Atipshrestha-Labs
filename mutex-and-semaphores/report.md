# Lesson 5: Mutex And Semaphores

## Introduction

Part 1 of this lab extension covered unprotected race conditions in the previous lab ([../race-condition-verification/](../race-condition-verification/)), where shared globals changed unpredictably across threads. This report covers Part 2 by testing two POSIX synchronization primitives in Ubuntu on WSL. Scenario 1 protects the shared bank balance with a mutex lock so deposits and withdrawals no longer overwrite each other. Scenario 2 uses a counting semaphore to cap a simulated database connection pool at three concurrent client threads.

## Scenario 1: Securing Critical Sections with Mutexes

### Source code

The program in [`src/s1_bank_mutex.c`](src/s1_bank_mutex.c) keeps the same bank account setup as Part 1: global `bank_balance` starts at `1000`, `depositor` adds `10` for 100,000 iterations, and `withdrawer` subtracts `10` for 100,000 iterations. A global `pthread_mutex_t account_lock` is initialized in `main()` before thread creation and destroyed after both threads join. Only the single line that updates `bank_balance` sits between `pthread_mutex_lock()` and `pthread_mutex_unlock()`, keeping the critical section small.

![Source code for s1_bank_mutex.c](screenshots/01-s1-code.png)

### Commands and observed results

From `mutex-and-semaphores/src`, I compiled `s1_bank_mutex.c` with `-O0` and `-pthread` and ran it five consecutive times:

```sh
gcc -O0 -Wall -Wextra -std=c11 -pthread s1_bank_mutex.c -o s1_bank_mutex && ./s1_bank_mutex
```

Compilation finished with 0 errors and 0 warnings on GCC 15.2.0 in Ubuntu on WSL (see [01-build.txt](outputs/01-build.txt) and [00-environment.txt](outputs/00-environment.txt)). The raw outputs are saved in [02-s1-five-runs.txt](outputs/02-s1-five-runs.txt).

![Five consecutive runs of s1_bank_mutex](screenshots/02-s1-five-runs.png)

| Run # | Expected Balance | Actual Final Balance | Difference |
| --- | --- | --- | --- |
| 1 | 1000 | 1000 | 0 |
| 2 | 1000 | 1000 | 0 |
| 3 | 1000 | 1000 | 0 |
| 4 | 1000 | 1000 | 0 |
| 5 | 1000 | 1000 | 0 |

### Observation

In the earlier unprotected Lesson 4 Q1 runs, the final balance never matched 1000: it landed at `-980860`, `-703060`, `262670`, `621560`, and `-324940` across five tries. After wrapping the update inside `pthread_mutex_lock(&account_lock)` and `pthread_mutex_unlock(&account_lock)`, every single run finished at exactly `1000` with a difference of `0`. Because the mutex allows only one thread inside the critical section at a time, the read, modify, and write steps for adding or subtracting `10` cannot overlap between the two threads. No update is overwritten even when the OS scheduler switches threads during the loop.

## Scenario 2: Resource Limiting with Counting Semaphores

### Source code

The program in [`src/s2_db_pool_semaphore.c`](src/s2_db_pool_semaphore.c) simulates a server with a maximum of 3 active database connections shared by 5 client threads. It initializes `sem_t db_pool` with `sem_init(&db_pool, 0, 3)` and records `start_time = time(NULL)` once in `main()` before spawning the threads so each line includes an elapsed timestamp prefix. Each client calls `sem_wait(&db_pool)`, prints when it acquires a connection, sleeps for 2 seconds to model a query, prints when it releases the connection, and calls `sem_post(&db_pool)`.

![Source code for s2_db_pool_semaphore.c](screenshots/03-s2-code.png)

### Commands and observed results

From `mutex-and-semaphores/src`, I compiled `s2_db_pool_semaphore.c` with 0 errors and 0 warnings and ran it twice in a row to observe both the 3-connection limit and real scheduling differences between runs:

```sh
gcc -O0 -Wall -Wextra -std=c11 -pthread s2_db_pool_semaphore.c -o s2_db_pool_semaphore && ./s2_db_pool_semaphore
```

The raw outputs are saved in [03-s2-semaphore-runs.txt](outputs/03-s2-semaphore-runs.txt).

![Two consecutive runs of s2_db_pool_semaphore](screenshots/04-s2-semaphore-runs.png)

| Run # | First Wave (~0s) | Second Wave (~2s) | Max Concurrent | Total Elapsed Time |
| --- | --- | --- | --- | --- |
| 1 | Threads 1, 3, 2 | Threads 4, 5 | 3 | 4s |
| 2 | Threads 1, 3, 2 | Threads 5, 4 | 3 | 4s |

![Database connection pool timeline for Run 1](screenshots/06-diagram-db-pool-timeline.png)

### Observation

In both runs, the semaphore capped active connections at 3. Threads 1, 3, and 2 entered immediately at `+0s`, while Threads 4 and 5 blocked inside `sem_wait(&db_pool)` until permits were freed at `+2s`. Once the second wave finished its 2-second sleep, the whole program ended at `4s`. Thread order still shifted across runs because of OS scheduling and Lecture 19 context switching. Even in the first wave, Thread 3 printed before Thread 2 in both runs. In Run 1, Threads 4 and 5 printed their acquire lines at `+2s` right after Threads 1 and 3 released and before Thread 2 printed its release line; in Run 2, Thread 1 printed releasing first (with Threads 3 and 2 also releasing before Threads 5 and 4 acquired), and Thread 5 acquired before Thread 4. Every individual `printf` line stayed completely intact without mid-line scrambling because `stdout` is line-buffered and `fflush(stdout)` flushes each complete line under per-stream locking.

## Discussion questions

### 1. Crash after `pthread_mutex_lock()` before unlock and deadlock

If Thread A calls `pthread_mutex_lock(&account_lock)` and crashes before calling `pthread_mutex_unlock(&account_lock)`, the normal POSIX mutex stays locked. When Thread B later tries to lock `account_lock`, the OS places Thread B in the waiting state forever because Thread A can never return to release it. This produces permanent blocking (a deadlock condition involving hold-and-wait and no preemption, since the OS does not forcibly take a normal mutex away from a dead thread). On Linux/POSIX systems, robust mutexes (`PTHREAD_MUTEX_ROBUST`) exist for recovery: if an owner dies holding one, the next waiter receives `EOWNERDEAD` so it can repair shared state and recover the lock. Standard default mutexes like the one used in Scenario 1 stall indefinitely instead.

### 2. Concurrency vs parallelism and CPU utilization (Lecture 13)

Lecture 13 separates concurrency (time-slicing multiple tasks) from parallelism (executing multiple instructions at the exact same instant on separate CPU cores). Adding a mutex generally decreases parallelism inside the protected critical section because threads must wait in line and run that section one at a time instead of running it simultaneously across cores. Under heavy contention, threads spend time blocked or waking up, which lowers CPU utilization and adds context-switch overhead. Code outside the lock can still run in parallel on multiple cores, so wrapping only the `bank_balance` update keeps the slowdown smaller than locking the entire 100,000-iteration loop.

### 3. Mutex vs semaphore and replacing `db_pool` with a mutex

A mutex enforces mutual exclusion with ownership: it allows only 1 thread inside the critical section, and only the thread that locked it should unlock it. A counting semaphore is a signaling counter initialized to `N` permits with no strict ownership rule, so any thread can call `sem_post()` to free a permit for a waiting thread.

![Comparison of binary mutex lock and counting semaphore](screenshots/05-diagram-mutex-vs-semaphore.png)

If `db_pool` in Scenario 2 were replaced with a mutex, only 1 of the 5 client threads could use the database at any moment instead of 3. The other 4 threads would wait in a queue and run strictly one after another. With each thread sleeping for 2 seconds, total elapsed time would rise from about `4s` (two waves of 3 and 2) to about `10s` (five sequential 2-second runs).

## Conclusion

The two experiments verified how POSIX synchronization fixes race conditions and manages shared capacity. In Scenario 1, protecting the bank account update with a mutex removed the lost updates seen in Part 1 and returned exactly `1000` on all five runs. In Scenario 2, initializing a counting semaphore to `3` limited five 2-second database clients to at most three active connections at once, completing both runs in `4s` while showing natural thread-order variation across runs with intact printed lines. Both primitives highlight the core trade-off in concurrent programming: locks guarantee correctness by restricting simultaneous execution, so choosing the right primitive and keeping critical sections small helps balance data safety against parallelism.
