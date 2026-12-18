# Project Discussion Guide

This is an AI-authored study aid for the xv6 RISC-V reduced project. Ahmed and Mohamed should verify the implementation, adapt this guide to the instructor's expectations, and explain the work in their own words. Do not present assistant-authored commits as student-authored work.

## Project in one minute

We extended the xv6 RISC-V teaching operating system with four user commands, four required system-call features, and two CPU scheduling modes. The new commands are `find`, `cp`, `wc`, and `diff`. The system-call work covers `getppid`, `getptable`, `uptime`, and `datetime`. The `ps` command exercises the parent-process and process-table calls. FCFS is non-preemptive; priority scheduling is preemptive.

The supplied requirements PDF describes four command and system-call assignments. Our team has two students, each responsible for two feature branches. Both students review and demonstrate both schedulers. Confirm that the instructor accepts this two-person allocation.

## Four branches and two students

| Branch | Student review owner | Assignment |
| --- | --- | --- |
| `student1-find-getppid` | Mohamed | `find`, `getppid`, shared `ps`, `findcheck` |
| `student2-cp-getptable` | Ahmed | `cp`, `getptable`, shared `ps`, `cpcheck` |
| `student1-wc-uptime` | Mohamed | `wc`, `uptime`, `wctimecheck` |
| `student2-diff-datetime` | Ahmed | `diff`, `datetime`, `diffcheck`, `datetimecheck` |

The original student PRs cover the first two branches. The later follow-up commits are AI-assisted. Each student should review the assigned code, contribute genuine work where required, and be ready to explain it.

## Where the implementation lives

| Area | Files to open | What to explain |
| --- | --- | --- |
| User commands | `user/find.c`, `user/cp.c`, `user/wc.c`, `user/diff.c` | Argument checks, file operations, errors, and output |
| User syscall interface | `user/user.h`, `user/usys.pl`, `kernel/syscall.h`, `kernel/syscall.c` | C declarations, generated RISC-V stubs, syscall numbers, and dispatch |
| Process calls and scheduling | `kernel/proc.c`, `kernel/proc.h`, `kernel/procinfo.h`, `kernel/trap.c` | Process snapshots, ready order, priority choice, and timer preemption |
| Time calls | `kernel/sysproc.c`, `kernel/datetime.c`, `kernel/datetime.h` | Locked uptime ticks and UTC calendar conversion |
| User demos | `user/ps.c`, `user/uptime.c`, `user/datetime.c`, `user/schedtest.c` | How users observe the kernel features |
| Build and automated checks | `Makefile`, `.github/workflows/test.yml`, `test-xv6.py` | Build flags, bootable user programs, and CI test coverage |

## How a system call reaches the kernel

1. A user program calls the C function declared in `user/user.h`.
2. `user/usys.pl` generates a small RISC-V assembly stub. The stub loads the syscall number into register `a7` and executes `ecall`.
3. The kernel dispatches that number through the table in `kernel/syscall.c`.
4. A handler in `kernel/sysproc.c` reads arguments and calls the kernel implementation.
5. Data returned to a user buffer is copied with xv6's checked `copyout` path.

For example, `ps` requests a bounded process snapshot with `getptable`, uses `getppid` for its own parent PID, and prints PID, PPID, state, size, and name.

## What the two schedulers do

- **FCFS:** When a process becomes runnable, the kernel assigns it a ready-order value. FCFS chooses the runnable process with the oldest value. Timer interrupts do not force a running process to yield; a process gives up the CPU when it blocks, exits, or yields.
- **Priority:** The kernel chooses the runnable process with the highest numeric priority. Equal priorities use ready-order to break ties. Timer interrupts yield the CPU, allowing a newly runnable higher-priority process to run.
- **Priority values:** The helper `setpriority(pid, priority)` accepts values from 0 through 31; larger values are higher priority. A child inherits its parent's priority. It exists to assign and demonstrate priorities.

`schedtest` records three events through a pipe. On one CPU, FCFS produces PHL and priority scheduling produces HPL. P marks the parent finishing its work, H marks the child starting at high priority, and L marks the child finishing at low priority.

## Suggested live demonstration

Start xv6 in one mode with `make clean && make SCHEDULER=FCFS CPUS=1 qemu`. In the xv6 shell:

```text
find . README
cp README copy.txt
diff README copy.txt
wc -l README
ps
uptime
datetime
schedtest
```

Show an identical-file result from `diff`, change `copy.txt`, and run `diff` again to show a line difference. Then exit QEMU, clean, and repeat with `make clean && make SCHEDULER=PRIORITY CPUS=1 qemu`. Use `schedtest` to explain the change in preemption behavior.

For non-interactive smoke tests, run these from the xv6 source directory:

```sh
make clean
CPUS=1 SCHEDULER=FCFS ./test-xv6.py reduced
make clean
CPUS=1 SCHEDULER=PRIORITY ./test-xv6.py reduced
```

The GitHub workflow also checks formatting, builds both scheduler configurations, runs stock xv6 user tests in preemptive mode, and runs crash-recovery and reduced-project smoke tests.

## Questions you should be able to answer

**Why does FCFS not switch at each timer tick?**  
The assignment defines FCFS as non-preemptive. The trap handler yields on timer interrupts only when the priority scheduler is selected.

**Why does priority scheduling need a ready-order value?**  
It gives equal-priority runnable processes a stable FIFO tie-break, instead of letting process-table scan order decide every tie.

**Why are pointers and capacities passed to `getptable`?**  
The kernel must validate the user buffer and its capacity before copying process information. It returns success or failure, and writes the number of copied rows to the supplied count pointer.

**How does `uptime` differ from `datetime`?**  
`uptime` reports the kernel's tick count since boot. `datetime` converts a build-time boot epoch plus elapsed machine time into UTC calendar fields.

**Is `datetime` a real wall clock?**  
The current implementation uses `BOOT_EPOCH + r_time() / TIMEBASE_FREQ`. It needs the course-provided epoch/configuration to represent the intended wall-clock time. The repository documents a 2024 fallback because the separate guide referenced by the PDF was not supplied.

**Which features are outside this reduced assignment?**  
The PDF removes `sleep`, `touch`, `mv`, `add`, `fact`, `tail`, and the listed extra system calls. It also removes turnaround-time and waiting-time reports; FCFS and priority scheduling remain required.

## Before presenting or submitting

- Build and run both scheduler configurations on the course-supported RISC-V/QEMU setup.
- Review the assigned source files and reproduce the demonstrations yourselves.
- Confirm the correct `BOOT_EPOCH` with the instructor or course guide.
- Confirm that a two-person group may use the supplied four-person requirements version.
- Keep student authorship truthful. The existing implementation history includes assistant-authored commits; each student still needs genuine, accurately attributed work if the course awards collaboration credit.
