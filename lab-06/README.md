# Lab 06: Process Creation and Synchronization

I used this folder to create child processes with `fork()`, run independent additions in each child, and synchronize the parent process with `wait()`.

## Files

- `brief/OS_6_lab.pdf` - original lab brief
- `src/process_approach.c` - Task 1 parent and three child processes
- `outputs/01-build.txt` - compiler check output

## Compile and run

From `lab-06/src` in Ubuntu on WSL, compile and run the program with:

```sh
gcc -Wall -o process_approach process_approach.c && ./process_approach
```
