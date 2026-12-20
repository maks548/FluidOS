# FluidOS project handoff

## Purpose and user preferences

FluidOS is Maksymilian's open-source learning project. The goal is to build
an independently developed operating system with its own kernel and eventually
a customizable, fluid graphical desktop. LunariaOS is a visual inspiration
only. The user is a beginner in C, assembly, operating systems and Git.
Explain concepts and changes in Polish, step by step, with practical examples.
The user wants the agent to do most of the building and document successful
milestones, commit them and push to GitHub. Keep repository documentation and
code in English. Personal Polish learning notes live in the ignored local
`LEARNING_PL.local.md` when available. Do not rely on that file being on GitHub.

## Repository and environment

- GitHub: https://github.com/maks548/FluidOS
- Main branch: `main`; remote traditionally named `origin`. Check the current
  branch, status and remote before working.
- Local checkout on the original Windows machine:
  `C:\Users\Maksymilian\Desktop\FluidOS\OS_GIT`.
- Target: x86-64, UEFI, QEMU `pc` machine. Development host: Windows with
  PowerShell. Use free tools. Test with virtual disks only. Do not attach or
  install onto a physical host disk.
- C freestanding kernel, small assembly stubs, Clang and LLD from LLVM.
  Limine is the current bootloader. A custom bootloader was deferred for later
  learning. QEMU and LLVM are expected under Program Files on Windows.
- Build downloads a pinned Limine v12.12.0 archive if absent and verifies
  SHA-256. Generated `build/` and `.tools/` are ignored by Git.

## Build and use

From PowerShell in the repository root

```powershell
.\scripts\build.ps1
.\scripts\run-qemu.ps1
```

If execution policy blocks scripts, see [Windows setup](DEVELOPMENT_WINDOWS.md)
for per-process invocation. QEMU displays the Limine menu, then the graphical
test screen. Press Enter to toggle the test button state, Q to return to the
terminal, and type `gui` to reopen it. The screen is keyboard-controlled.
Alt+F1 and Alt+F2 switch terminal sessions. Type `help` for shell commands.
Serial output appears in PowerShell. Stop QEMU with Ctrl+C in PowerShell.

For the virtual installer, build first and run

```powershell
.\scripts\run-qemu.ps1 -InstallTarget
```

Press Q in the graphical screen, type `install`, then `install confirm`.
After completion stop QEMU and run

```powershell
.\scripts\run-qemu.ps1 -BootInstalled
```

The installer checks the dedicated marked 32 MiB virtual target. It creates
an MBR/FAT16 UEFI boot volume containing the current kernel and Limine.
It refuses an unmarked or already installed target. The separate 4 MiB data
image is not the installation target. Existing images are reused, so a second
install to the same target is refused. See [milestone 016](BOOT-MILESTONE-016.md).

## Current implementation

- `kernel/kernel.c` owns boot requests, initialization, the main event loop
  and GUI/TTY switching. `kernel/limine.h` contains the protocol declarations;
  `kernel/linker.ld` lays out the kernel ELF.
- `kernel/console_display.c` draws text and rectangles directly into the
  Limine 32-bit RGB framebuffer using its pitch and color masks. It contains
  a 5x7 bitmap font, terminal rendering and the simple GUI test. There is no
  mouse driver, window manager or desktop yet.
- `keyboard.c`, `tty.c`, `shell.c` and `editor.c` implement PS/2 keyboard
  input, two virtual terminals, line editing, command dispatch and a text
  editor. Use Ctrl+S to save in the editor and Ctrl+Q to exit. If unsaved,
  press Ctrl+Q twice to discard.
- `gdt.c`, `gdt_load.S`, `interrupts.c`, `exceptions.S`, and `timer.c`
  set up GDT/TSS, IDT, exception handling, legacy PIC and timer/keyboard
  interrupts. The double fault has a dedicated stack.
- `memory.c`, `pmm.c` and `heap.c` handle boot memory information,
  physical page allocation and a kernel heap. The heap uses Limine's
  direct-map offset.
- `ramfs.c` and `fs_commands.c` provide directories, text files and binary
  ELF storage. Ordinary files have a 1024-byte limit; four dedicated payload
  slots hold binary files up to 8192 bytes. `writehex` and `appendhex` accept
  binary chunks. See [milestone 017](BOOT-MILESTONE-017.md).
  Commands include `pwd`, `ls`, `cd`, `mkdir`, `touch`, `cat`, `write`,
  `append`, `rm`, `rmdir`, `cp`, `mv` and `stat`.
- `ata.c` and `diskfs.c` save filesystem snapshots on the marked QEMU IDE
  data disk. Two slots and checksums help recover the last valid snapshot.
  `sync` requests a save. The format is FluidOS-specific, version 2.
- `user.c` and `user_entry.S` load a bounded x86-64 ELF into Ring 3, with
  write/exit syscalls via interrupt 0x80. The embedded boot program
  `/bin/hello` is read-only and can be run as `hello`. Execution is
  synchronous, one program at a time. The shell's `ps` and `wait PID` commands
  inspect the eight most recent run records; there is no scheduler or
  background execution. See [milestone 018](BOOT-MILESTONE-018.md).
- The four-page Ring 3 stack has unmapped guard pages on both sides; see
  [milestone 019](BOOT-MILESTONE-019.md). Stack overflow termination has not
  yet been exercised by a dedicated test ELF.
- User root page tables and owned pages are grouped into a per-run address
  space; see [milestone 020](BOOT-MILESTONE-020.md). Runs remain synchronous.
- Each run now selects a process-owned kernel stack through `TSS.RSP0` and
  stores its entry kernel RSP in the process record; see
  [milestone 021](BOOT-MILESTONE-021.md). Interrupt-frame switching is still
  pending.
- User-originated interrupt frames and CR3 are copied into process records;
  see [milestone 022](BOOT-MILESTONE-022.md). Interrupt return restores the
  active process from its copied frame, but does not reschedule another
  process; see [milestone 023](BOOT-MILESTONE-023.md).
- `spawn path` prepares a process and `run` starts ready entries. Timer IRQs
  rotate among their saved Ring 3 frames, CR3 values and TSS kernel stacks;
  see [milestone 024](BOOT-MILESTONE-024.md). The queue is limited to the
  eight process history slots and needs further stress testing.
- User syscall 3 now blocks a process for a requested number of timer ticks;
  timer interrupts mark expired sleepers ready, and `run` can resume their
  saved frames. See [milestone 025](BOOT-MILESTONE-025.md). This was verified
  in QEMU using a temporary `/bin/hello` that slept for 100 ticks: `run`
  returned to the shell, `ps` showed the process ready after wakeup, and a
  second `run` resumed it and printed the greeting. `user/hello.c` was restored
  before the final build.
- `installer.c` and `installer_blob.S` implement the dedicated virtual-disk
  installer. The launcher and build logic live in `scripts/`.

## History and verification

The milestones progressed from UEFI boot and framebuffer text to keyboard,
shell, memory management, interrupts, persistent storage, editor, Ring 3 ELF
execution, read-only executable filesystem mounting and virtual installation.
See the individual `docs/BOOT-MILESTONE-*.md` files for historical tests and
limits. [GUI test](GUI-TEST.md) describes the latest graphical smoke test.
At commit `37c800d`, the build succeeded and a headless QEMU boot logged
`GUI test opened`; the test sent Enter, Q and then `gui` through the QEMU
monitor and captured a framebuffer screenshot. The installer was previously
verified by booting the installed virtual disk.

## Next work

The next planned work is stress testing process behavior, especially timer
fairness across multiple CPU-bound processes, waking sleepers while another
process is running, waking a sleeper when the shell is active, and recovering
after one queued process faults while another remains runnable. The queue is
limited to eight history slots. There are no priorities, signals, process
arguments or parent/child relation. Inspect `kernel/user.c`,
`kernel/interrupts.c` and `kernel/user_entry.S` before extending scheduling.
After those tests, choose the next milestone from `../PROJECT_PLAN.md`; its
older high-level entries may lag the implementation. Avoid claiming physical
hardware support or a finished desktop.

## Latest verified repository state

- Latest commits: `a9963cf` adds syscall sleep/timer wakeup and `e082de4`
  records its QEMU verification. Both were pushed to `origin/main`.
- The final build and `scripts/verify-ramfs.ps1` passed after restoring the
  temporary sleep test program. The tree was clean and `main` matched
  `origin/main` at handoff.
- To reproduce the sleep test, temporarily add a syscall 3 wrapper in
  `user/hello.c` and call it with 100 ticks before the greeting; rebuild and
  boot QEMU. In the GUI press Q, type `hello` then `run`. The prompt should
  return while the process sleeps. After the tick deadline, `ps` should show
  PID 1 as ready. Another `run` should resume it and print its greeting.
  Restore `user/hello.c` and rebuild before committing any changes.
- When QEMU is launched with `-monitor stdio` and serial redirected to a
  file, a reliable manual check is to issue monitor `sendkey` commands, use
  `screendump` for the framebuffer, and inspect the screenshot. The shell's
  `Command: ...` traces also appear in serial output. A temporary PPM-to-BMP
  conversion can make QEMU screenshots viewable; do not commit generated
  screenshots or test disks from `build/`.

## Git and handoff workflow

1. Inspect `git status --short --branch`, recent commits and the relevant
   files. Preserve user changes and avoid unrelated edits.
2. Make a small change, document behavior and limitations, then build and
   exercise it in QEMU when possible.
3. Stage only intended files, commit with a descriptive message and push
   `git push origin main` when working on main with the user's authorization.
   If branches diverge, inspect both histories before integrating. Never
   force-push or discard changes to resolve a rejection.
4. Report the test result, commit and push status, and concise Polish usage
   instructions to the user. If a test or push was blocked, state that clearly.
