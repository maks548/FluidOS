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
