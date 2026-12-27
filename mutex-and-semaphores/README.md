# Lesson 5: Mutex And Semaphores

I used this folder to test Part 2 of the thread synchronization lab extension in Ubuntu on WSL: protecting a shared bank balance with a POSIX mutex and limiting a simulated database connection pool to 3 concurrent client threads with a counting semaphore. Part 1 (unprotected race conditions) is in [../race-condition-verification/](../race-condition-verification/).

## Files

- `brief/mutex_semaphore.pdf` - original lab extension sheet
- `src/s1_bank_mutex.c` - Scenario 1 bank account protected with a mutex
- `src/s2_db_pool_semaphore.c` - Scenario 2 database connection pool with a counting semaphore (limit 3)
- `outputs/` - environment info, build log, and execution output logs
- `screenshots/` - code captures, terminal run captures, and whiteboard diagrams
- `report.md` - full markdown report with observations, discussion answers, and diagrams
- `report.pdf` - exported PDF lab report

## Compile and run

From `mutex-and-semaphores/src` in Ubuntu on WSL, compile and run each program with:

```sh
gcc -O0 -Wall -Wextra -std=c11 -pthread s1_bank_mutex.c -o s1_bank_mutex && ./s1_bank_mutex
gcc -O0 -Wall -Wextra -std=c11 -pthread s2_db_pool_semaphore.c -o s2_db_pool_semaphore && ./s2_db_pool_semaphore
```

The full write-up, observed tables, and discussion answers are in [report.md](report.md) and [report.pdf](report.pdf).
