/* A freestanding FluidOS user program. */
static long call_write(const char *text, unsigned long length) {
    long result;
    __asm__ volatile("int $0x80" : "=a"(result) : "a"(1L), "D"(text), "S"(length) : "memory", "cc");
    return result;
}

__attribute__((noreturn)) void _start(void) {
    static const char message[] = "Hello from a FluidOS user program!\n";
    call_write(message, sizeof(message) - 1);
    __asm__ volatile("int $0x80" : : "a"(2L), "D"(0L) : "memory", "cc");
    for (;;) __asm__ volatile("pause");
}
