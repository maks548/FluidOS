.section .rodata
.balign 8
.global hello_elf_start
.global hello_elf_end
hello_elf_start:
    .incbin "build/hello.elf"
hello_elf_end:
