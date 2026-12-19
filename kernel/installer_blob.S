.section .rodata
.balign 8
.global installer_efi_start
.global installer_efi_end
installer_efi_start:
    .incbin ".tools/limine/limine-binary/BOOTX64.EFI"
installer_efi_end:
