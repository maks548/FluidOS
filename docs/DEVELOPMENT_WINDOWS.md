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

The first FluidOS milestone will use QEMU with UEFI firmware and a virtual boot image. Do not select or attach a real host disk when launching the emulator.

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

## NASM

NASM assembles low-level x86 code. The WinGet package is:

```powershell
winget install --exact --id NASM.NASM --source winget --accept-package-agreements --accept-source-agreements
```

Verify it with:

```powershell
nasm -v
```
