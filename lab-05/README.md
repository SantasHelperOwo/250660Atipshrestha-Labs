# Lab 05: C Function Types

I used this folder to classify four C functions by whether they accept arguments and return a value.

## Files

- `brief/OS_5_lab.pdf` - original lab brief
- `src/type1.c` - function with no arguments and no return value
- `src/type2.c` - function with no arguments and a return value
- `src/type3.c` - function with arguments and no return value
- `src/type4.c` - function with arguments and a return value
- `outputs/` - environment, build, run, and assembly logs
- `screenshots/` - terminal captures for program runs and assembly output
- `report.md` - function comparison table, observed outputs, and assembly observations

## Compile and run

From `lab-05/src` in Ubuntu on WSL, compile and run each program with:

```sh
gcc -Wall -Wextra -o type1 type1.c && ./type1
gcc -Wall -Wextra -o type2 type2.c && ./type2
gcc -Wall -Wextra -o type3 type3.c && ./type3
gcc -Wall -Wextra -o type4 type4.c && ./type4
```

The results and assembly breakdown are in [report.md](report.md).
