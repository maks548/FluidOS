# Milestone 015: Executables in the filesystem

The boot filesystem exposes the compiled hello ELF as the read-only file
`/bin/hello`. The shell searches `/bin` for names and accepts explicit paths
such as `/bin/hello` or `./hello` from the directory containing the file.
The loader reads the file through the filesystem interface.

Try `ls /bin`, `stat /bin/hello`, `hello` and `/bin/hello`.
The file is binary, so `cat` reports its type. Write and removal operations
are rejected for the boot program.

## Current limits

The program is embedded at build time and mounted read-only after loading the
saved filesystem. Existing data is preserved if `/bin` or `/bin/hello`
conflicts with the mount. In that case the serial log reports the conflict.
The writable filesystem still stores text files up to 1024 bytes. Installing
arbitrary ELF files and copying binary files are future steps.

The QEMU run exercised listing, metadata, execution by name and path, and
rejection of writes to the boot program.
