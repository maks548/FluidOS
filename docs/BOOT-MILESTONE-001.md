# Milestone 001: First kernel boot

## Goal

Build and boot a minimal freestanding C kernel for x86-64 in QEMU with UEFI firmware. Limine provides the initial bootloader so this milestone can focus on the kernel and boot handoff.

## Decisions

- Use Limine `v12.12.0` and verify the official binary archive SHA-256 before extraction: `c79f417dbda8f431c6907f1306da83205fe4200130d7d5011786d290e860ff40`.
- Compile a freestanding ELF kernel with the installed LLVM Clang and LLD toolchain.
- Use QEMU's directory-backed virtual FAT disk for the boot files. QEMU's Windows `vvfat` backend requires the `rw` option in this setup, so its guest-visible directory is only the generated `build/esp` tree. It contains copies of the boot files, never a host or physical disk. A distributable ISO is a later milestone.
- Use the QEMU-bundled x86-64 UEFI firmware. Do not attach any host physical disk.
- Print `FluidOS kernel reached` to the emulated serial port, then halt. This is a simple, observable first proof.
- Do not require NASM for this milestone; use C/Clang's inline x86 I/O instructions for the serial message.

## Acceptance criteria

1. A documented PowerShell build command fetches Limine only when needed, checks its pinned SHA-256, compiles the kernel, and prepares a UEFI boot directory.
2. A documented PowerShell command launches QEMU with UEFI and only the generated FAT directory attached.
3. QEMU starts Limine, whose menu includes a FluidOS entry and automatically selects it after a short timeout.
4. The serial output contains `FluidOS kernel reached` after the kernel is entered.
5. The QEMU command and scripts do not reference or attach a Windows physical disk.

## Verification

- Run `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1` and confirm successful compilation and image preparation.
- Run `powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run-qemu.ps1`; allow Limine's timeout to choose FluidOS and confirm the serial message.
- Inspect the QEMU invocation to ensure it attaches only the generated build directory as a virtual FAT disk and uses the bundled UEFI firmware. The x86-64 firmware package supplies a separate variables template; QEMU receives a writable per-project copy in `build/`.

## Non-goals

No custom bootloader, installer, live environment, storage driver, filesystem implementation, GUI, or physical hardware boot is included in this milestone.

## Verified result

On 2026-12-16, the documented build command compiled `kernel/kernel.c` with Clang and linked `build/kernel.elf` with LLD. QEMU 11.1.0 then booted the generated FAT directory through its bundled x86-64 UEFI firmware and Limine v12.12.0. Serial output contained `FluidOS kernel reached`. This confirms the kernel entry point ran in the VM; it does not yet test physical hardware.

## Sources

- [Limine v12.12.0 release](https://github.com/limine-bootloader/limine/releases/tag/v12.12.0)
- [Limine v12 configuration](https://github.com/limine-bootloader/limine/blob/v12.x/CONFIG.md)
- [QEMU virtual FAT disk documentation](https://www.qemu.org/docs/master/system/images.html#virtual-fat-disk-images)
