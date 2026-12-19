# Milestone 008: RAM filesystem

FluidOS now has an in-memory filesystem shared by both terminals. It starts with
`/home` and `/tmp`. Each terminal has its own current directory.

## Try it

```text
mkdir demo
cd demo
write note hello
cat note
append note world
cp note copy
mv copy renamed
stat renamed
ls
cd /
```

`write` replaces file contents or creates a file. `append` adds text without inserting
a separator. `touch` creates an empty file. `rm` removes files and `rmdir` removes
empty directories that are not in use. `cp` and `mv` require a destination that
does not exist. Paths can be absolute or relative and support `.` and `..`.

## Implementation and limits

`kernel/ramfs.c` owns the directory tree and file contents. `kernel/fs_commands.c`
connects shell commands to it. The initial limits are 64 nodes including the root,
31 characters per name and 1024 bytes per text file. Paths are single words in
the shell. Contents disappear when FluidOS restarts. There is no disk driver,
permission model or persistent storage yet.

The QEMU run exercised creation, writing, appending, copying, renaming, reading,
deletion and protection of a current directory.
