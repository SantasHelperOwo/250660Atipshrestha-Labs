# Operating Systems Lab Work

C programs and reports for seven operating-systems labs and two class tasks, run in Ubuntu on WSL.

## Labs

- [Lab 2: Process Lifecycles](lab-02/) · [report](lab-02/report.md) · [screenshots](lab-02/screenshots/)
- [Lab 2.1: C Libraries, Linking and ELF](lab-02-1/) · [report](lab-02-1/report.md) · [screenshots](lab-02-1/screenshots/)
- [Lab 3: Data Types and Memory](lab-03/) · [report](lab-03/report.md) · [screenshots](lab-03/screenshots/)
- [Lab 3.1: Text and Initialized Data](lab-03-1/) · [report](lab-03-1/report.md) · [screenshots](lab-03-1/screenshots/)
- [Lab 3.2: BSS, Heap and Stack](lab-03-2/) · [report](lab-03-2/report.md) · [screenshots](lab-03-2/screenshots/)
- [Lab 5: Classification of C Functions](lab-05/) · [report](lab-05/report.md) · [screenshots](lab-05/screenshots/)
- [Lab 6: Process Creation and Synchronization](lab-06/) · [report](lab-06/report.md) · [screenshots](lab-06/screenshots/)
- [Class Task: Race Condition Verification](race-condition-verification/) · [report](race-condition-verification/report.md) · [pdf](race-condition-verification/report.pdf) · [screenshots](race-condition-verification/screenshots/)
- [Lesson 5: Mutex And Semaphores](mutex-and-semaphores/) · [report](mutex-and-semaphores/report.md) · [pdf](mutex-and-semaphores/report.pdf) · [screenshots](mutex-and-semaphores/screenshots/)

## Compile examples

Run these from Ubuntu on WSL. Each example uses a source file in that lab's `src/` folder.

### Lab 2

```sh
cd lab-02/src && gcc task1_alive.c -o task1
```

### Lab 2.1

```sh
cd lab-02-1/src && gcc procinfo.c -o procinfo
```

### Lab 3

```sh
cd lab-03/src && gcc -Wall -Wextra exercise1_sizes.c -o exercise1_sizes
```

### Lab 3.1

```sh
cd lab-03-1/src && gcc -g demo2.c -o demo2
```

### Lab 3.2

```sh
cd lab-03-2/src && gcc -g demo.c -o demo
```

### Lab 5

```sh
cd lab-05/src && gcc -Wall -Wextra type1.c -o type1
```

### Lab 6

```sh
cd lab-06/src && gcc -Wall process_approach.c -o process_approach
```

### Class Task: Race Condition Verification

```sh
cd race-condition-verification/src && gcc -O0 -Wall -Wextra -std=c11 -pthread q1_bank_race.c -o q1_bank_race
```

### Lesson 5: Mutex And Semaphores

```sh
cd mutex-and-semaphores/src && gcc -O0 -Wall -Wextra -std=c11 -pthread s1_bank_mutex.c -o s1_bank_mutex
```
