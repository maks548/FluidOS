# Windows Development Setup

This guide covers the Windows host tools used to build and run FluidOS. FluidOS itself runs inside an emulated machine; these commands do not install it on the host computer.

## QEMU

QEMU emulates a computer so the kernel can be started and debugged without using a physical disk. Install the free Windows build with WinGet:

```powershell
winget install --exact --id SoftwareFreedomConservancy.QEMU --source winget --accept-package-agreements --accept-source-agreements
```

Check that QEMU is installed:

```powershell
& "$env:ProgramFiles\qemu\qemu-system-x86_64.exe" --version
```

On some Windows setups, `qemu-system-x86_64` is not immediately available as a command because the QEMU directory is not on `PATH`. The full-path command above avoids that dependency. Open a new PowerShell window after installation before checking whether the short command became available.

The first FluidOS milestone uses QEMU with bundled UEFI firmware. Its FAT boot volume is built from `build/esp`, a generated directory containing copies of FluidOS boot files. The Windows QEMU build needs its FAT directory backend in read/write mode; the guest only sees this generated folder. Do not select or attach a physical host disk.

## LLVM / Clang and LLD

Clang compiles the kernel's C code, and LLD links it into a kernel image. Install the official LLVM Windows x64 package through WinGet:

```powershell
winget install --exact --id LLVM.LLVM --source winget --accept-package-agreements --accept-source-agreements
```

Check the compiler and linker:

```powershell
clang --version
ld.lld --version
```

The LLVM 23.1.7 installer downloaded about 640 MB. The installed `C:\Program Files\LLVM` folder measured about 3.05 GB on the current development machine; the exact size depends on the release and selected components.

## Build and run the first kernel

From the repository folder in PowerShell, compile the kernel and prepare the virtual boot volume:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

Then start QEMU:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-qemu.ps1
```

The Limine menu should select FluidOS after three seconds. The kernel draws a text terminal in the QEMU window. Click the QEMU window, type a command, and press Enter; Backspace edits the line. Try `help`, `echo hello`, `about`, and `clear`. These commands are built into the kernel; FluidOS cannot run separate programs yet. Press Ctrl+C in the PowerShell window to stop the virtual machine.

The build script downloads the pinned Limine binary archive only if it is missing, checks its SHA-256, compiles the freestanding kernel with Clang, links it with LLD, and prepares `build/esp`. Downloaded tools and generated files stay local and are ignored by Git.

## NASM

NASM assembles low-level x86 code. The WinGet package is:

```powershell
winget install --exact --id NASM.NASM --source winget --accept-package-agreements --accept-source-agreements
```

Verify it with:

```powershell
nasm -v
```
