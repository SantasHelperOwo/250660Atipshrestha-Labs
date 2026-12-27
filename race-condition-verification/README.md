# Class Task: Race Condition Verification

I used this folder to test two unsynchronized POSIX thread (`pthreads`) race-condition scenarios in Ubuntu on WSL: concurrent deposits and withdrawals on a shared bank balance, and three threads writing single-character tags into a shared 50-byte log buffer.

## Files

- `brief/race_condition.pdf` - original class task sheet
- `src/q1_bank_race.c` - Question 1 bank account race condition demo
- `src/q2_log_race.c` - Question 2 overloaded shared log buffer demo (1000 iterations per thread into `log_buffer[50]`)
- `src/q2_log_race_delay.c` - Question 2 brief-aligned 5-iteration comparison variant with a 1 ms `nanosleep()` pause
- `outputs/` - environment info, build log, and execution output logs
- `screenshots/` - code captures, terminal run captures, and memory/timeline diagrams
- `report.md` - full markdown report with observations, discussion answers, and diagrams
- `report.pdf` - exported PDF lab report

## Compile and run

From `race-condition-verification/src` in Ubuntu on WSL, compile and run each program with:

```sh
gcc -O0 -Wall -Wextra -std=c11 -pthread q1_bank_race.c -o q1_bank_race && ./q1_bank_race
gcc -O0 -Wall -Wextra -std=c11 -pthread q2_log_race.c -o q2_log_race && ./q2_log_race
gcc -O0 -Wall -Wextra -std=c11 -pthread q2_log_race_delay.c -o q2_log_race_delay && ./q2_log_race_delay
```

The full write-up, observed tables, and discussion answers are in [report.md](report.md) and [report.pdf](report.pdf).
