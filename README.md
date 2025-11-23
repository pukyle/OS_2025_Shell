# Shell implementation for the Operating Systems

A custom C-based shell implementation for the Operating Systems course (Lab 2). This project demonstrates core OS concepts including process creation, execution, file descriptor manipulation, and inter-process communication via pipes.
<img width="1397" height="728" alt="image" src="https://github.com/user-attachments/assets/3a1b71eb-fd37-4636-9591-37dacc96af9d" />

## Features

This shell supports the following functionalities:

### 1. Built-in Commands
* `cd [directory]`: Change the current working directory.
* `pwd`: Print the current working directory.
* `echo [args...]`: Display a line of text (supports `-n` flag).
* `help`: Display information about the shell.
* `exit`: Terminate the shell.
* `record`: Show command history.

### 2. External Commands
* Executes standard system programs (e.g., `ls`, `cat`, `mkdir`, `grep`, etc.) by forking a child process and using `execvp`.

### 3. I/O Redirection
* **Input Redirection (`<`)**: Read input from a file instead of standard input.
    * Example: `cat < input.txt`
* **Output Redirection (`>`)**: Write output to a file instead of standard output (overwrites existing files).
    * Example: `ls > file_list.txt`

### 4. Pipeline (`|`)
* Connects multiple commands, directing the output of one command to the input of the next using `pipe()` and `dup2()`.
    * Example: `cat file.txt | grep keyword | wc -l`
<img width="1391" height="725" alt="image" src="https://github.com/user-attachments/assets/dab45e54-fc81-4dc8-8be0-b8bc3eb95303" />

---

## Project Structure

```text
.
├── makefile           # Build script
├── my_shell.c         # Main entry point
├── demo.txt           # Test file provided for the lab
├── include/           # Header files
│   ├── builtin.h
│   ├── command.h
│   └── shell.h
└── src/               # Source code implementation
    ├── builtin.c      # Built-in command logic
    ├── command.c      # Input parsing and string handling
    └── shell.c        # Core shell logic (Fork, Exec, Pipe, Redirection)
```
## Compilation & Usage
### Prerequisites
* GCC Compiler
* Make tool
* Linux environment (Ubuntu recommended)
### Build
To compile the project, run:
```text
make
```
This will generate an executable file named my_shell.
### Run
Start the shell:
```text
./my_shell
```
### Clean
To remove object files and executables:
```text
make clean
```
<img width="1393" height="682" alt="image" src="https://github.com/user-attachments/assets/e4f550d1-ece1-4f12-89ae-6a24f8eb0984" />

## Testing Examples
Here are some test cases to verify the functionality:
### 1. Basic Execution
```text
>>> $ ls -l
>>> $ echo Hello Operating System
```
### 2. Built-in Commands
```text
>>> $ mkdir test_folder
>>> $ cd test_folder
>>> $ pwd
```
### 3. Redirection
```text
>>> $ cat ../demo.txt > output.txt
>>> $ cat output.txt
```
### 4. Pipeline
```text
>>> $ cat ../demo.txt | grep OS
```
