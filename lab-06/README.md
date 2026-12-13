# Lab 06: Process Creation and Synchronization

I used this folder to create child processes with `fork()`, run independent additions in each child, and synchronize the parent process with `wait()`.

## Files

- `brief/OS_6_lab.pdf` - original lab brief
- `src/process_approach.c` - Task 1 parent and three child processes
- `outputs/` - build log and single, five-run, and fifty-run raw output logs
- `screenshots/` - terminal captures for single, five-run, and fifty-run executions
- `report.md` - Mermaid process diagram, source code, observed results, and analysis

## Compile and run

From `lab-06/src` in Ubuntu on WSL, compile and run the program with:

```sh
gcc -Wall -o process_approach process_approach.c && ./process_approach
```

The flow diagram, 50-run tally, and scheduler analysis are in [report.md](report.md).
