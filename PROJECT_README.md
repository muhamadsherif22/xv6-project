# xv6 RISC-V reduced project

This project implements the reduced requirements in the supplied PDF on top of the MIT xv6 RISC-V teaching OS.

## Scope

### User commands

- `find <start-directory> <file-name>` recursively searches below the starting directory and prints a path for each matching regular file. It skips `.` and `..`, checks path bounds, and reports traversal errors. `find ?` prints help.
- `cp <source> <destination>` copies a regular file, checks for source/destination identity, handles partial writes, and closes both files on every path. `cp ?` prints help.
- `wc [-l] [-w] [-c] [-L] [file ...]` counts lines, words, UTF-8 characters, and longest line length in characters. Invalid UTF-8 bytes each count as one character. Words are separated by ASCII whitespace. With no flags it prints line, word, and character counts. Multiple input files produce a `total` row. `wc ?` prints help.
- `diff <file1> <file2>` compares corresponding lines, reports 1-indexed differences, identifies lines present on only one side, and prints `Files are identical` for equal files. It exits with 0 for identical files, 1 for differences, and 2 for errors. `diff ?` prints help.

### System calls and demonstrations

- `getppid()` returns the caller's parent PID (0 when there is no parent).
- `getptable(buffer, capacity, &count)` copies a bounded process snapshot containing PID, PPID, state, memory size, and name. As required by the PDF, it returns 1 on success and 0 on failure.
- `uptime()` uses xv6's existing tick counter; the `uptime` user command displays the returned ticks.
- `datetime(&value)` copies year, month, day, hour, minute, and second. The `datetime` command displays UTC.
- `ps` exercises both `getppid` and `getptable`, and prints the required `PID PPID STATE SIZE NAME` table.

`setpriority(pid, priority)` is an additional helper system call for assigning and demonstrating priorities. Higher values mean higher priority; new processes inherit their parent's priority. It is included because the scheduling requirement needs a way to assign process priorities.

### Scheduling

- FCFS chooses the runnable process that has waited longest in the ready queue. Timer interrupts do not preempt a running process in this mode.
- Priority mode chooses the highest-priority runnable process, breaking ties by ready-queue arrival order. Timer interrupts yield the CPU so a higher-priority runnable process can preempt a lower-priority process.
- No turnaround-time, waiting-time, or scheduling-metrics report is added.
- The stock xv6 `usertests` preemption test is run with `SCHEDULER=PRIORITY` in CI. CI separately builds the default FCFS configuration; FCFS intentionally does not preempt on timer interrupts.

## Datetime configuration

The separate guide referenced by the PDF was not attached. The fallback implementation computes seconds as `BOOT_EPOCH + r_time() / TIMEBASE_FREQ`, converts that UTC epoch to calendar fields, and defaults `BOOT_EPOCH` to 2024-01-01 00:00:00 UTC (`1704067200`). `TIMEBASE_FREQ` defaults to 10,000,000 Hz, matching the timer interval used by the upstream xv6 QEMU configuration. Override `BOOT_EPOCH` to the value in your course guide if one is supplied.

## Two-student work split

| Student | Commands | System calls and demos |
| --- | --- | --- |
| Ahmed | `find`, `wc` | `getppid`, `uptime`, shared `ps` integration |
| Mohamed | `cp`, `diff` | `getptable`, `datetime`, `ps` integration |

This proposed review split follows the existing student branch names. Both students should review and demonstrate both schedulers.

Both students should review and understand the scheduler implementation, then contribute an authentic commit of their own before merging the work. Assistant-authored commits must not be represented as student-authored work.

## GitHub workflow

Create a shared repository from the course-approved xv6 starter and add both students as collaborators. Work from separate branches and submit pull requests:

```sh
git switch main
git pull --ff-only
git switch -c ahmed-find-wc-getppid-uptime
# Ahmed reviews and commits his own assigned changes.
git push -u origin ahmed-find-wc-getppid-uptime

git switch main
git pull --ff-only
git switch -c mohamed-cp-diff-getptable-datetime
# Mohamed reviews and commits his own assigned changes.
git push -u origin mohamed-cp-diff-getptable-datetime
```

Open a pull request for each branch, review it together, merge both into `main`, then resolve conflicts and verify the integrated tree. Keep commit authorship accurate; don't enter passwords into source files or Git history.

## Build and run

The kernel Makefile exposes `SCHEDULER=FCFS` and `SCHEDULER=PRIORITY` options. Use a single QEMU CPU (`CPUS=1`) when demonstrating order and preemption so multiple cores do not run processes concurrently. Build and run in the Linux environment with the RISC-V cross compiler and QEMU required by the xv6 starter.

Build and run each mode separately, cleaning between modes because Make does not rebuild objects when only compiler flags change:

```sh
make clean
make SCHEDULER=FCFS CPUS=1 qemu
```

Then exit QEMU, clean, and run:

```sh
make clean
make SCHEDULER=PRIORITY CPUS=1 qemu
```

In each xv6 shell, run `schedtest`. With one CPU, FCFS prints `schedtest: order PHL` and priority mode prints `schedtest: order HPL`. P marks the parent finishing its work, H marks the child starting at high priority, and L marks the child finishing at low priority. A pipe records the order. The reduced assignment does not require scheduling metrics.

Suggested command demonstrations:

```sh
find . README
cp README copy.txt
wc README copy.txt
diff README copy.txt
echo changed > copy.txt
diff README copy.txt
ps
uptime
datetime
```

On Ubuntu, install the build dependencies and run the automated checks from the repository root.

```sh
sudo apt-get update
sudo apt-get install -y build-essential gcc-riscv64-linux-gnu qemu-system-riscv bc perl python3
make clean
CPUS=1 SCHEDULER=FCFS ./test-xv6.py reduced
make clean
CPUS=1 SCHEDULER=PRIORITY ./test-xv6.py reduced
```

To exit an interactive QEMU session, press Ctrl-A followed by X.
