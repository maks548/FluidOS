# Milestone 012: Persistent virtual disk

The QEMU launcher creates a separate 4 MiB data image at
`build/fluidos-data.img` if it does not exist. The boot volume remains separate.
The kernel accesses the data image through the secondary legacy IDE channel in
the QEMU `pc` machine. It checks a disk marker before writing.

Successful file changes automatically save a filesystem snapshot. The kernel
alternates between two slots, checksums the payload and writes the header after
flushing the payload. On boot it loads the newest valid snapshot. `sync` requests
another save. If the disk is unavailable, the shell warns that changes are in RAM.

## Try it

Build and start QEMU using the [Windows guide](DEVELOPMENT_WINDOWS.md). Enter
`write /tmp/hello hello`, stop QEMU and start it again. Enter `cat /tmp/hello`.
The data image stays in the build directory across builds and restarts.

The QEMU verification used a separate temporary image and two boots. The second
boot loaded the snapshot and displayed the saved text.

## Limits

The filesystem still has the RAM filesystem limits of 64 nodes and 1024 bytes
per text file. This is a FluidOS snapshot format, not FAT or ext4. The driver
supports the configured QEMU IDE device only. Keep backups of the image if its
contents matter. Do not attach physical disks.
