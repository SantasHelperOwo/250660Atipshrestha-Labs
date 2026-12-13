# Lab 06: Process Creation and Synchronization

## Introduction

I compiled and ran Task 1 (`process_approach.c`) in Ubuntu on WSL to observe how a parent process creates three child processes with `fork()`, runs independent additions in each child, and waits for all three children to finish with `wait(NULL)`.

```mermaid
flowchart TD
    A["Parent starts main and prints banner"] --> B["pid1 = fork()"]
    B -->|"pid1 == 0"| C["Child 1: calculate_sum(10, 5, 1) and return 0"]
    B -->|"pid1 > 0"| D["pid2 = fork()"]
    D -->|"pid2 == 0"| E["Child 2: calculate_sum(50, 25, 2) and return 0"]
    D -->|"pid2 > 0"| F["pid3 = fork()"]
    F -->|"pid3 == 0"| G["Child 3: calculate_sum(100, 200, 3) and return 0"]
    F -->|"pid3 > 0"| H["Parent calls wait(NULL) three times"]
    C -.-> H
    E -.-> H
    G -.-> H
    H --> I["Parent prints completion line and returns 0"]
```

## Source code

The program in [`src/process_approach.c`](src/process_approach.c) defines `calculate_sum` and forks three children sequentially from `main`:

```c
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

// Simplified function: Performs a simple two-number addition
void calculate_sum(int a, int b, int id) {
  int total = a + b;
  printf("[Child Process %d] Math: %d + %d = %d\n", id, a, b, total);
}

int main() {
  pid_t pid1, pid2, pid3;
  printf("[Parent Process] Forking children to perform parallel calculations...\n\n");

  // Process 1: Calculates 10 + 5
  pid1 = fork();
  if (pid1 == 0) {
     calculate_sum(10, 5, 1);
     return 0; // Child 1 finishes and exits
  }

  // Process 2: Calculates 50 + 25
  pid2 = fork();
  if (pid2 == 0) {
     calculate_sum(50, 25, 2);
     return 0; // Child 2 finishes and exits
  }

  // Process 3: Calculates 100 + 200
  pid3 = fork();
  if (pid3 == 0) {
     calculate_sum(100, 200, 3);
     return 0; // Child 3 finishes and exits
  }

  // Parent waits for all three children to finish
  wait(NULL);
  wait(NULL);
  wait(NULL);

  printf("\n[Parent Process] All children finished their work. Exiting.\n");
  return 0;
}
```

## Commands and observed results

From `lab-06/src`, I compiled `process_approach.c` and ran a single execution:

```sh
gcc -Wall -o process_approach process_approach.c && ./process_approach
```

The compiler produced no warnings. In the terminal capture, the parent printed its initial message, the three children printed `10 + 5 = 15`, `50 + 25 = 75`, and `100 + 200 = 300`, and the parent printed its final exit message after all three completed.

![Single compile and run of process_approach](screenshots/01-single-run.png)

Next, I ran the binary five times in a loop to check whether the child lines changed order across consecutive runs:

```sh
for i in 1 2 3 4 5; do ./process_approach; echo "--- run $i"; done
```

In every one of the five runs (`run 1` through `run 5`), Child 1 printed first, Child 2 second, and Child 3 third.

![Five consecutive runs of process_approach](screenshots/02-five-runs.png)

Finally, I ran the program 50 times and tallied the observed child output orderings:

```sh
for i in $(seq 1 50); do ./process_approach | grep -o 'Child Process [0-9]' | tr '\n' ','; echo; done | sort | uniq -c
```

The tally printed:

```text
     50 Child Process 1,Child Process 2,Child Process 3,
```

All 50 runs produced the sequence `Child Process 1,Child Process 2,Child Process 3,`. The corresponding raw logs are saved in [01-single-run.txt](outputs/01-single-run.txt), [02-five-runs.txt](outputs/02-five-runs.txt), and [03-fifty-runs-tally.txt](outputs/03-fifty-runs-tally.txt). In the file-redirected logs `01-single-run.txt` and `02-five-runs.txt`, C standard output used block buffering rather than line buffering, so each child inherited and flushed the buffered parent banner line, whereas the interactive terminal runs flushed the banner line before `fork()`.

![Fifty-run child output ordering tally](screenshots/03-fifty-runs-tally.png)

## Analysis and observation answers

### Does the output always print in strict numerical order?

In my terminal runs, every execution printed in strict numerical order: Child 1, then Child 2, then Child 3 in the single run, in all 5 loop runs, and in all 50 tally runs (`50` out of `50`). Even though every observed run came out in order `1, 2, 3`, the operating system CPU scheduler does not guarantee that order. Once `fork()` creates a child process, the child enters the kernel's ready queue as an independent runnable process alongside the parent and sibling processes. The scheduler chooses which ready process runs on a CPU core based on system load, priorities, time slices, and interrupts. Because each child here only performs one addition and a short `printf`, Child 1 usually finishes and writes to standard output before the parent finishes forking Child 2 and Child 3. Under heavier CPU load or different scheduling timing, the children can run and print in any order.

### Why each child's `return 0` stops it from forking more children

After `fork()`, both the parent and the new child resume at the instruction immediately following `fork()`. Inside `if (pid1 == 0)`, Child 1 executes `calculate_sum(10, 5, 1)` and hits `return 0;`, which exits `main` and terminates Child 1 immediately. Without `return 0;`, Child 1 would continue past the `if` block and execute `pid2 = fork()` and `pid3 = fork()`, spawning extra grandchild processes instead of leaving all three `fork()` calls to the parent. Child 2's `return 0;` similarly prevents it from reaching `pid3 = fork()`.

### Why there are three `wait(NULL)` calls

Each `wait(NULL)` call blocks the parent process until one child terminates and collects its exit status so the finished child does not remain in the process table as a zombie. Because the parent creates three child processes, it calls `wait(NULL)` three times to ensure all three children have finished before the parent prints `[Parent Process] All children finished their work. Exiting.`.

### Memory isolation between parent and children

When `fork()` creates a child process, the operating system gives the child its own separate virtual address space initialized with copies of the parent's memory pages (using copy-on-write on Linux). Local variables such as `pid1`, `pid2`, `pid3`, and `total` inside `calculate_sum` belong to each process's own address space, so execution in one child cannot overwrite variables in the parent or in sibling children.

## Conclusion

I compiled and ran `process_approach.c` across single, five-run, and fifty-run tests in WSL. All 50 tallied runs printed Child 1, Child 2, and Child 3 in order, while `return 0;` kept each child from forking additional processes and the three `wait(NULL)` calls synchronized the parent before exit.
