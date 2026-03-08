# MemWatch

MemWatch is a production-quality runtime instrumentation library in C for detecting memory leaks, double frees, and invalid frees on Linux and macOS. 

It works by intercepting allocation functions (`malloc`, `calloc`, `realloc`, `free`) at runtime through dynamic symbol resolution, keeping an internal hashmap of tracked allocations, and verifying proper program deallocation on exit.

## Compilation

To compile both the library and the test program, simply run:

```bash
make
```

### Supported Operating Systems
* **Linux**: Uses `LD_PRELOAD`
* **macOS**: Uses `DYLD_INSERT_LIBRARIES`

## Usage

You can run MemWatch on any compiled C/C++ program by forcing the library to load before any others upon execution.

### Linux
```bash
LD_PRELOAD=./memwatch.so ./test_program
```

### macOS
If your system blocks dynamic loading due to System Integrity Protection (SIP) on system binaries, make sure to apply this to a custom-built non-entitled binary instead of a system binary like `/usr/bin/ls` or `/bin/echo`.

```bash
DYLD_INSERT_LIBRARIES=./memwatch.dylib DYLD_FORCE_FLAT_NAMESPACE=1 ./test_program
```

### Example Output
When memory leaks and invalid frees happen:
```text
===== MEMWATCH REPORT =====

Total allocations: 45
Total frees: 42
Invalid/Double frees detected: 2

Leaked allocations:

Leak 1:
Address: 0x7f9910a12
Size: 256 bytes
Allocated at:
  main
  create_leak

Total leaked memory: 256 bytes
===========================
```

---

## Detailed Guide: How to Run and Test

### 1. Understanding the Test Program (`tests/leak_test.c`)
MemWatch comes with a built-in test program that intentionally triggers various memory issues so you can see how it detects them:
- **`create_leak()`**: Allocates `256 bytes` using `malloc()` but forgets to `free()` it.
- **`double_free_example()`**: Allocates memory and calls `free()` twice on the same pointer.
- **`invalid_free_example()`**: (Disabled by default on macOS to avoid native crashes) Attempts to `free()` a stack variable instead of a heap-allocated pointer.
- **Main function leak**: Allocates another `1024 bytes` that it fails to free.

### 2. Building the Project
Open your terminal and navigate to the `MemWatch` directory:
```bash
cd /Users/uday/Documents/MemWatch
make clean
make
```
*This command compiles:*
1. The dynamic library (`memwatch.dylib` on macOS, or `memwatch.so` on Linux).
2. The executable test program (`test_program`).

### 3. Running MemWatch on the Test Program

MemWatch is a dynamic library, which means you don't need to rebuild the target program to track its memory. Instead, you "inject" MemWatch into the program's memory space at runtime.

#### On macOS
To run the test program with MemWatch injected on a Mac, you must instruct the dynamic linker (`dyld`) to load our library _before_ the system's standard libraries. This intercepts the standard `malloc` and `free` routines.

Copy and paste this command into your terminal:
```bash
DYLD_INSERT_LIBRARIES=./memwatch.dylib DYLD_FORCE_FLAT_NAMESPACE=1 ./test_program
```

#### On Linux
Linux uses `LD_PRELOAD`, which accomplishes the same goal of injecting our tracker ahead of `glibc`:
```bash
LD_PRELOAD=./memwatch.so ./test_program
```

### 4. Analyzing the Output
When you run the command above, the program will execute normally and print its logic to the terminal. As soon as the program finishes and terminates, MemWatch will hijack the exit routine to dump an analysis:

1. **Total Allocations / Frees**: You'll see how many total memory operations occurred.
2. **Invalid/Double Frees**: If the counter is higher than 0, there are dangerous pointer handling scenarios.
3. **Leaked Allocations**: For every un-freed pointer, MemWatch will trace back the call stack.
4. **Stack Trace**: You will see exactly which function, and down to the specific `main -> create_leak` execution path, created the block of memory that went missing.

### 5. Using MemWatch on Your Own Projects!
Because MemWatch intercepts at the OS level, you can use it on **any C/C++ program** you write!

Just compile your own program normally:
```bash
gcc -g -o my_app my_app.c
```
And then run it through MemWatch:
```bash
DYLD_INSERT_LIBRARIES=/Users/uday/Documents/MemWatch/memwatch.dylib DYLD_FORCE_FLAT_NAMESPACE=1 ./my_app
```
*(Make sure to compile your code with the `-g` flag so MemWatch can properly resolve function names in the stack trace instead of just showing raw hexadecimal memory addresses).*
