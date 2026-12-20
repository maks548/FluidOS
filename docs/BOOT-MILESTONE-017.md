# Milestone 017: Writable binary files

The writable RAM filesystem now stores binary ELF files up to 8192 bytes.
Four fixed payload slots are available; ordinary files retain their 1024-byte
limit. `writehex path hex-bytes` creates or replaces a file from hexadecimal
bytes, and `appendhex path hex-bytes` appends another chunk. Hex input must be
even-length and each command is limited by the shell input line capacity. Use
`stat` to inspect the resulting file and run it by path when it is a supported
x86-64 ELF.

For example, split a program into chunks that fit on a shell line. Start with
`writehex /home/demo 7f454c46...`, then use `appendhex /home/demo ...` for each
remaining chunk. The bytes are decoded before they are stored; `cat` is not a
binary display tool.

`cp`, `rm`, text replacement, disk snapshots and the ELF loader use the binary
payload interface. The persistent snapshot format is version 2 and has room
for four 8 KiB payloads. Version 1 snapshots are rejected instead of being
interpreted as the new layout. Existing user data disks may need to be reset
to a fresh marked QEMU data image before they can save version 2 snapshots.

## Verification

Run the host-side RAM filesystem test and the normal build:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\verify-ramfs.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

The RAM filesystem test writes a 4664-byte ELF-shaped image, appends data,
copies it, exports and imports a snapshot, then replaces it with text and
checks that the binary slot is released.

The user also manually verified `writehex /home/test 414243`, `stat
/home/test`, `sync`, and `stat /home/test` after restarting QEMU. The file
remained present at 3 bytes.

## Limits

The ELF loader still applies its existing ELF validation and memory limits.
Only four large files can occupy payload slots at once. The shell's finite
line buffer means larger binaries must be sent in several `appendhex`
commands. The hex interface is for development and learning, not an efficient
package installer. There is no host-to-guest file transfer protocol yet.
