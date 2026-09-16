# A Shell in 500 Lines of C

### Operating Systems (2025) · Lab 2 · NCKU CSIE

**A working Unix shell — built-ins, external commands, I/O redirection and
pipelines — written directly on `fork`, `execvp`, `pipe` and `dup2`, with
`system()` prohibited.**

<p>
  <img alt="course" src="https://img.shields.io/badge/course-Operating%20Systems%202025%20%C2%B7%20NCKU%20CSIE-4a3aa7">
  <img alt="language" src="https://img.shields.io/badge/language-C-2a78d6">
  <img alt="syscalls" src="https://img.shields.io/badge/syscalls-fork%20%C2%B7%20execvp%20%C2%B7%20pipe%20%C2%B7%20dup2-eda100">
  <img alt="size" src="https://img.shields.io/badge/~515%20lines-1baf7a">
</p>

---

## Abstract

A shell looks like a text-processing program and is really an exercise in
process control. Almost nothing it does is about parsing; it is about what a
process inherits across `fork`, what survives `exec`, and which file descriptor
a program will find on its standard output when it starts running.

This implementation covers the four graded requirements — the `cd` built-in,
external command execution, `<` and `>` redirection, and `|` pipelines — in
about 515 lines across four translation units. The interesting parts are not
the features but the two places where the implementation is *almost* right:
its pipeline runs stages sequentially rather than concurrently, which
deadlocks on inputs above 64 KiB, and its parser leaves two fields of each
pipeline node uninitialised. Both are demonstrated with a reproducer in
[`docs/results.md`](docs/results.md) and discussed in §6, because a shell that
is wrong in an interesting way is worth more than one that is quietly wrong.

---

## Contents

- [1. The loop](#1-the-loop)
- [2. Parsing into a command list](#2-parsing-into-a-command-list)
- [3. Built-ins versus external commands](#3-built-ins-versus-external-commands)
- [4. Redirection](#4-redirection)
- [5. Pipelines](#5-pipelines)
- [6. Discussion and limitations](#6-discussion-and-limitations)
- [7. Building and running](#7-building-and-running)
- [8. References](#8-references)

---

## 1. The loop

```mermaid
flowchart TD
    A["read_line()"] --> B["split_line()<br/>→ struct cmd"]
    B --> C{"single command?"}
    C -- "no" --> P["execute_pipeline()"]
    C -- "yes" --> D{"built-in?"}
    D -- "yes" --> E["save fds → redirect →<br/>call in this process →<br/>restore fds"]
    D -- "no" --> F["execute_command()<br/>fork + dup2 + execvp + waitpid"]
    E --> G["free the command list"]
    F --> G
    P --> G
    G --> A
    style E fill:#1baf7a,color:#fff,stroke:none
    style F fill:#2a78d6,color:#fff,stroke:none
    style P fill:#eb6834,color:#fff,stroke:none
```

The single structural decision in the whole program is the split between the
green and blue paths. A built-in **must** run in the shell's own process — `cd`
in a child would change the child's working directory and then the child would
exit, achieving nothing. An external command **must** run in a child, or
`execvp` would replace the shell itself.

---

## 2. Parsing into a command list

The input grammar is deliberately small: three operators (`|`, `<`, `>`), no
quoting, everything separated by spaces. `split_line()` therefore tokenises on
spaces and builds a linked list of `cmd_node`, one node per pipeline stage:

```c
struct cmd_node {
    char **args;            /* argv for execvp                     */
    int    length;
    char  *in_file;         /* filename after '<', or NULL         */
    char  *out_file;        /* filename after '>', or NULL         */
    struct cmd_node *next;  /* next pipeline stage                 */
};
```

`cat demo.txt | grep os > out.txt` becomes two nodes: `{cat, demo.txt}` and
`{grep, os}` with `out_file = "out.txt"`. The tokens are not copied — `strtok`
writes NULs into the input buffer and the nodes point into it, which is why the
buffer is freed only after the command has finished executing.

---

## 3. Built-ins versus external commands

Six built-ins (`cd`, `pwd`, `echo`, `help`, `exit`, `record`) are dispatched
through parallel name and function-pointer tables, so adding one is two array
entries. `record` prints the last 16 command lines from a ring buffer that
`read_line()` maintains.

Everything else is an external command, and the sequence is the one every Unix
shell runs:

```c
pid_t pid = fork();
if (pid == 0) {
    /* …set up file descriptors here, while still our own process… */
    execvp(current_cmd->args[0], current_cmd->args);
    fprintf(stderr, "MyShell: Command execution failed: %s\n", current_cmd->args[0]);
    exit(EXIT_FAILURE);                 /* execvp only returns on failure */
} else {
    do { waitpid(pid, &status, WUNTRACED); }
    while (!WIFEXITED(status) && !WIFSIGNALED(status));
}
```

The `exit(EXIT_FAILURE)` after `execvp` is not defensive padding — it is
required. `execvp` returns only when it fails, and without the `exit` a failed
lookup would leave a second copy of the shell running, reading the same
terminal.

---

## 4. Redirection

All of the work happens in the child, in the window between `fork` and `execvp`,
because that is the only moment when the process is under the shell's control
*and* its descriptor table is the one the new program will inherit.

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)"  srcset="docs/figures/fig1-fd-table-dark.png">
  <source media="(prefers-color-scheme: light)" srcset="docs/figures/fig1-fd-table-light.png">
  <img alt="File descriptor table through fork, open and dup2"
       src="docs/figures/fig1-fd-table-light.png" width="900">
</picture>
</div>

> **Figure 1.** `ls > out.txt`. `dup2(3, 1)` makes descriptor 1 refer to the
> same open file as 3. `ls` is never told anything: it writes to fd 1 as always.

```c
if (current_cmd->out_file != NULL) {
    int fd = open(current_cmd->out_file, O_RDWR | O_CREAT | O_TRUNC, 0644);
    dup2(fd, STDOUT_FILENO);
    close(fd);
}
```

`O_TRUNC` is what makes `>` overwrite rather than append, and `0644` is the mode
used only if `O_CREAT` actually creates the file.

Built-ins need the same treatment but cannot fork, so the shell redirects
**itself**, runs the built-in, and puts its own descriptors back:

```c
int saved_stdout = dup(STDOUT_FILENO);      /* keep a handle on the terminal */
/* … open, dup2, run the built-in … */
dup2(saved_stdout, STDOUT_FILENO);          /* restore */
close(saved_stdout);
```

Forgetting the restore would leave the shell's own prompt redirected into the
file for the rest of the session.

---

## 5. Pipelines

`execute_pipeline()` walks the list, creating one pipe per adjacent pair and
carrying the read end forward:

```c
int prev_read_fd = STDIN_FILENO;
while (curr != NULL) {
    int current_out = STDOUT_FILENO;
    if (curr->next) { pipe(pipe_fds); current_out = pipe_fds[1]; }

    execute_command(curr, prev_read_fd, current_out);

    if (prev_read_fd != STDIN_FILENO) close(prev_read_fd);
    if (curr->next) { close(current_out); prev_read_fd = pipe_fds[0]; }
    curr = curr->next;
}
```

Each stage's output descriptor becomes the next stage's input descriptor, and
the parent closes every end it is not using — an unclosed write end means the
reader never sees EOF and hangs at the end of the stream.

This is correct for the graded test cases, and it has a specific, reproducible
failure:

<div align="center">
<picture>
  <source media="(prefers-color-scheme: dark)"  srcset="docs/figures/fig2-pipeline-dark.png">
  <source media="(prefers-color-scheme: light)" srcset="docs/figures/fig2-pipeline-light.png">
  <img alt="Sequential versus concurrent pipeline execution"
       src="docs/figures/fig2-pipeline-light.png" width="900">
</picture>
</div>

> **Figure 2.** `execute_command()` waits for its child before returning, so
> stage *n+1* is not created until stage *n* has exited. Nothing is reading the
> pipe while the first stage writes to it.

---

## 6. Discussion and limitations

**The pipeline deadlocks above 64 KiB — verified, not theorised.** Because
`execute_command()` forks *and waits*, the second stage does not exist while the
first is running. The first stage writes into a pipe with no reader, and the
kernel blocks the writer as soon as the pipe buffer fills. The buffer on this
machine is 65,536 bytes, and the boundary is exactly there:

| Input | Result |
| ---: | --- |
| 65,520 B | completes |
| 69,600 B | **hangs** |

```bash
printf 'cat /tmp/big.txt | wc -l\nexit\n' | timeout 12 ./my_shell ; echo "exit=$?"
# exit=124     — bash on the same file prints 4000
```

The fix is structural rather than a patch: `execute_command()` should return the
child's pid without waiting, `execute_pipeline()` should fork every stage first,
and only then `waitpid` for all of them. Full reproducer in
[`docs/results.md`](docs/results.md).

**Pipeline nodes are read before they are initialised.** `split_line()` sets
`in_file` and `out_file` to `NULL` on the head node only; nodes allocated for
later stages get neither, and `execute_command()` tests both. Valgrind names the
exact lines:

```
Conditional jump or move depends on uninitialised value(s)
   at 0x109FE2: execute_command (shell.c:36)      <- if (current_cmd->in_file != NULL)
   at 0x10A05B: execute_command (shell.c:50)      <- if (current_cmd->out_file != NULL)
 Uninitialised value was created by a heap allocation
```

It usually works, because fresh kernel pages are zero-filled and the garbage
pointer happens to be `NULL`. That is luck. Using `calloc`, or factoring node
creation into one initialising helper, removes the whole class of problem.

**`args` is a fixed array of 10 with no bounds check.** An eleventh argument
writes past the end of the allocation. `args_length` exists as a variable but is
never used to grow the array.

**Built-ins cannot appear in a pipeline.** The built-in check runs only when
`head->next == NULL`, so `echo hi | cat` forks `echo` as an external command. It
happens to work because `/bin/echo` exists; `cd x | cat` would silently do
nothing. Real shells run built-ins in a forked child when they appear in a
pipeline, accepting that the side effects are lost.

**The parser is whitespace-only and quote-free.** `ls>out` is one token and
fails; `echo "hello world"` passes the quotes through to `echo`. Both are
allowed by the lab's stated input format, but they are the first things a user
would try.

**No job control, no `$?`, no variable expansion, no globbing.** Out of scope
for the lab, and each is a substantial piece of work — globbing alone means
`opendir` plus pattern matching per argument.

---

## 7. Building and running

```bash
make            # → ./my_shell
./my_shell
make clean
```

```text
>>> $ pwd
>>> $ cd src
>>> $ ls -l
>>> $ cat ../demo.txt > out.txt
>>> $ cat ../demo.txt | grep os
>>> $ record
>>> $ exit
```

Requires gcc and a Linux environment; built with `-Wall -g`, so it runs under
`gdb` and `valgrind` as-is.

---

## 8. References

1. A. Silberschatz, P. Galvin, G. Gagne. *Operating System Concepts.*
   Chapter 3, Processes.
2. W. R. Stevens, S. A. Rago. *Advanced Programming in the UNIX Environment*,
   3rd ed. Chapters 8 and 15.
3. `man 2 fork`, `man 3 exec`, `man 2 pipe`, `man 2 dup2`, `man 7 pipe`
   — the last documents the 64 KiB buffer that §6 runs into.

---

## Provenance

Implementation by **部政佑 (Cheng-Yu Pu)** — Department of Computer Science and
Information Engineering, National Cheng Kung University
([github.com/pukyle](https://github.com/pukyle)).

Written for *Operating Systems* (2025), Lab 2, NCKU CSIE. The `cmd` / `cmd_node`
structures, the header layout and `demo.txt` come from the course template; the
implementations in `src/` are mine. The lab handout is not redistributed here.

Released under the [MIT License](LICENSE).
