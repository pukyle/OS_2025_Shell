# Verification notes

Two behaviours described in the README's Discussion section were confirmed by
running the shell, not by reading it. Both are reproducible.

## 1. A pipeline deadlocks once the first stage writes past the pipe buffer

`execute_command()` forks *and waits* before returning, so `execute_pipeline()`
creates stage *n+1* only after stage *n* has exited. While the first stage runs
there is no reader on the pipe, so the writer blocks as soon as the kernel pipe
buffer fills.

The buffer on this machine is 65,536 bytes (`fcntl(fd, F_GETPIPE_SZ)`), and the
boundary is exactly where that predicts:

| Input size | Result |
| ---: | --- |
| 32,720 B | completes |
| 61,440 B | completes |
| 65,520 B | completes |
| 69,600 B | **hangs** |
| 131,040 B | **hangs** |

Reproduce:

```bash
python3 -c "open('/tmp/big.txt','w').write(('x'*79+'\n')*4000)"   # 320 KB
printf 'cat /tmp/big.txt | wc -l\nexit\n' | timeout 12 ./my_shell ; echo "exit=$?"
# exit=124  (timed out)

bash -c 'cat /tmp/big.txt | wc -l'                                 # control
# 4000
```

## 2. Pipeline command nodes are read before they are initialised

`split_line()` initialises `in_file` and `out_file` on the head node only. Nodes
created for later pipeline stages get neither, and `execute_command()` tests
both. Valgrind reports the uninitialised reads with the exact lines:

```
==1685== Conditional jump or move depends on uninitialised value(s)
==1685==    at 0x109FE2: execute_command (shell.c:36)      <- if (current_cmd->in_file != NULL)
==1685==    by 0x10A224: execute_pipeline (shell.c:116)
==1685==    by 0x10A42F: shell (shell.c:185)
==1685==    by 0x10950E: main (my_shell.c:22)
==1685==  Uninitialised value was created by a heap allocation
==1685==    at 0x4846828: malloc

==1685== Conditional jump or move depends on uninitialised value(s)
==1685==    at 0x10A05B: execute_command (shell.c:50)      <- if (current_cmd->out_file != NULL)
```

Reproduce:

```bash
printf 'cat demo.txt > /tmp/a.txt\ncat /tmp/a.txt | grep os\nexit\n' \
    | valgrind --track-origins=yes ./my_shell
```

The pipeline usually works anyway, because fresh pages from the kernel are
zero-filled and the garbage pointer happens to be `NULL`. That is luck, not
correctness: once the heap has been reused the same test can open an arbitrary
address as a filename.

## Environment

| | |
| --- | --- |
| Kernel | Linux 6.18 x86-64 |
| Compiler | gcc 13.3.0, `-Wall -g` |
| Valgrind | memcheck, `--track-origins=yes` |
| Pipe capacity | 65,536 bytes |
