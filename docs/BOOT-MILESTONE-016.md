# Milestone 016: Virtual disk installer

FluidOS can install its current kernel and Limine UEFI loader onto a dedicated
virtual disk. The installer creates an MBR partition table and a FAT16 EFI
partition containing the boot files.

## Run the installer

Build FluidOS and start QEMU from PowerShell in the repository directory.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-qemu.ps1 -InstallTarget
```

In FluidOS enter `install` to see the target and instructions. Enter
`install confirm` to write the bootable system to the virtual target. Wait
for the completion message, then stop QEMU and start the installed image.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-qemu.ps1 -BootInstalled
```

## Target protection

The launcher creates `build/fluidos-install.img` only when it is absent.
The installer requires the dedicated IDE slave device, exactly 32 MiB,
with the `FLUIDINSTALLTARGET` marker. It refuses an unmarked or already
installed target. The separate `fluidos-data.img` is never selected for
installation. The partition table is written last after the files are flushed.

The QEMU verification installed onto a fresh test image, then booted the kernel
using that image as the only boot disk.

## Limits

This installer targets the QEMU IDE layout only. It installs the running kernel
and UEFI loader, not a copy of the user's data disk. It has no partition editor,
physical disk support, package selection or recovery interface. A failed
installation may leave partial files in the marked target.
