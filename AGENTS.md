# FluidOS agent entry point

Read [the project handoff](docs/AGENT-HANDOFF.md) first, then inspect the code
and relevant milestone documents for the task at hand. The handoff describes
the current implementation and the user's working preferences.

Work in small, testable milestones. Use PowerShell on Windows and test in QEMU.
Keep shared code and documentation in English. Explain changes to the user in
Polish, including the relevant files and how to run or test them. The user has
authorized committing and pushing successful project milestones to GitHub.
Check the working tree and remote state first, preserve unrelated changes, and
never force-push. Record test results and limitations in the relevant docs.

## Current handoff

Read `docs/AGENT-HANDOFF.md` for the full repository map, workflow and next
steps. At the latest verified state, `main` contains pushed commits `a9963cf`
(user-process `sleep(ticks)` and timer wakeup) and `e082de4` (QEMU verification
notes). The final build and RAMFS verification passed, and the working tree
was clean.

The latest QEMU test temporarily made `user/hello.c` sleep for 100 ticks.
`run` returned to the shell while the process slept; `ps` showed it ready after
the deadline; a second `run` resumed it and printed the greeting. The temporary
program change was reverted. The milestone is documented in
`docs/BOOT-MILESTONE-025.md`.

Continue with process stress testing: timer fairness across CPU-bound
processes, sleep/wakeup while another process runs, waking from the shell, and
fault recovery with another runnable process. Review `kernel/user.c`,
`kernel/interrupts.c` and `kernel/user_entry.S` first. The process queue is
limited to eight history slots. Run the PowerShell build and QEMU checks,
record results in the milestone and handoff docs, and commit and push each
successful milestone. Never force-push.
