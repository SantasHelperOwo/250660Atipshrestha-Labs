# Lab 05: Classification of C Functions by Arguments and Return Values

## Introduction

I compiled and ran four small C programs in Ubuntu on WSL (`gcc` 15.2.0, kernel `4.4.0-26100-Microsoft`) to compare the four function categories defined by whether a function accepts arguments and returns a value. I also inspected the Intel-syntax assembly at `-O0` for `get_fixed_number` and `add` to see how arguments and return values move through registers.

```mermaid
flowchart TD
    A["Classify C functions"] --> B["Type 1: no args, no return (print_something)"]
    A --> C["Type 2: no args, return int (get_fixed_number)"]
    A --> D["Type 3: int args, no return (print_sum)"]
    A --> E["Type 4: int args, return int (add)"]
```

## Function types and outputs

Each program in `src/` isolates one signature pattern:

| Type | Source file | Function signature | Arguments | Return value | Expected output | Observed output |
| --- | --- | --- | --- | --- | --- | --- |
| Type 1 | `src/type1.c` | `void print_something(void)` | No | No | `No arguments and No return!` | `No arguments and No return!` |
| Type 2 | `src/type2.c` | `int get_fixed_number(void)` | No | Yes (`int`) | `Got: 42` | `Got: 42` |
| Type 3 | `src/type3.c` | `void print_sum(int a, int b)` | Yes (`int, int`) | No | `Sum is: 8` | `Sum is: 8` |
| Type 4 | `src/type4.c` | `int add(int a, int b)` | Yes (`int, int`) | Yes (`int`) | `Result: 8` | `Result: 8` |

From `lab-05/src`, I compiled each file with `-Wall -Wextra` and ran all four binaries:

```sh
gcc -Wall -Wextra -o type1 type1.c && ./type1
gcc -Wall -Wextra -o type2 type2.c && ./type2
gcc -Wall -Wextra -o type3 type3.c && ./type3
gcc -Wall -Wextra -o type4 type4.c && ./type4
```

The compiler produced no warnings, and every binary printed the exact string expected by the brief. The raw logs are saved in [00-environment.txt](outputs/00-environment.txt) and [01-compile-and-run.txt](outputs/01-compile-and-run.txt).

![Compile and run all four C function types](screenshots/01-compile-and-run.png)

## Summary of observations

To inspect how values cross a function boundary at the machine level, I emitted unoptimized Intel-syntax assembly for `type2.c` and `type4.c`, printed the `get_fixed_number` and `add` functions, and deleted the temporary `.s` files afterward:

```sh
gcc -S -O0 -masm=intel -o type2.s type2.c && gcc -S -O0 -masm=intel -o type4.s type4.c
sed -n '/^get_fixed_number:/,/ret/p' type2.s
sed -n '/^add:/,/ret/p' type4.s
rm -f type2.s type4.s
```

The extracted assembly is recorded in [02-assembly.txt](outputs/02-assembly.txt) and shown in the terminal capture below.

![Intel assembly for get_fixed_number and add](screenshots/02-assembly.png)

### Registers for arguments and return values

- In `get_fixed_number`, the instructions after setting up `rbp` are `mov eax, 42`, `pop rbp`, and `ret`. The function reads no argument registers and places the return value `42` into `eax`.
- In `add`, `mov DWORD PTR -4[rbp], edi` stores the first `int` argument (`5`) from `edi` onto the stack frame, and `mov DWORD PTR -8[rbp], esi` stores the second `int` argument (`3`) from `esi` onto the stack frame.
- `add` then loads `-4[rbp]` into `edx` (`mov edx, DWORD PTR -4[rbp]`), loads `-8[rbp]` into `eax` (`mov eax, DWORD PTR -8[rbp]`), and executes `add eax, edx`, leaving the return value `8` in `eax` before `pop rbp` and `ret`.

### Meaning of `void` and `()` in signatures

- A `void` return type (`void print_something(void)` and `void print_sum(int a, int b)`) tells the compiler that the function returns no value to its caller.
- Writing `(void)` in the parameter list explicitly declares that the function takes zero arguments.
- Empty parentheses `()` (as in `int main()` in `type4.c`) also specify zero parameters under GCC 15.2.0's default C23 language standard (`__STDC_VERSION__` `202311L`, recorded in [00-environment.txt](outputs/00-environment.txt)). In C standards prior to C23 (`C17` and earlier), `()` in a function declaration meant an unspecified parameter list rather than zero parameters.

### Behavior of `return`

- The `return` statement ends execution of the current function immediately and transfers control back to the caller via `ret`.
- When returning an `int`, the compiled code places the expression's value into `eax` before `ret` (`mov eax, 42` in `get_fixed_number`, and `add eax, edx` in `add`). In `main`, `return 0;` finishes the program with exit status `0`.

## Conclusion

I verified all four C function types in WSL, confirmed their outputs against the brief, and traced argument passing through `edi` and `esi` and integer return values through `eax` in the `-O0` assembly output.
