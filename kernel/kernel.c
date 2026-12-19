#include <stdint.h>
#include "limine.h"
#include "keyboard.h"
#include "tty.h"
#include "shell.h"
#include "console_display.h"
#include "memory.h"
#include "pmm.h"
#include "interrupts.h"
#include "ramfs.h"
#include "timer.h"
#include "gdt.h"
#include "heap.h"
#include "diskfs.h"
#include "user.h"
#include "installer.h"

/* Limine scans these marker sections to recognise the kernel protocol. */
__attribute__((used, section(".limine_requests_start"), aligned(8)))
static volatile uint64_t limine_requests_start[] = {
    0xf6b8f4b39de7d1ae, 0xfab91a6940fcb9cf,
    0x785c6ed015d3e316, 0x181e920a7852b9d9
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile uint64_t limine_base_revision[] = {
    0xf9562b2d5c95a6c8, 0x6a7b384944536bdc, 3
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = { 0xc7b1dd30df4c8b88, 0x0a82e883a194f07b,
            0x9d5827dcd881dd75, 0xa3148604f6fab11b },
    .revision = 0, .response = 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_memmap_request memmap_request = {
    .id = { 0xc7b1dd30df4c8b88, 0x0a82e883a194f07b,
            0x67cf3d9d378a806f, 0xe304acdfc50c3c62 },
    .revision = 0, .response = 0
};
__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = { 0xc7b1dd30df4c8b88, 0x0a82e883a194f07b,
            0x48dcf1cb8ad2b852, 0x63984e959a98244b },
    .revision = 0, .response = 0
};
__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_executable_file_request executable_request = {
    .id = { 0xc7b1dd30df4c8b88, 0x0a82e883a194f07b,
            0xad97e90e83f1ed67, 0x31eb5d1c5ff23b69 },
    .revision = 0, .response = 0
};

__attribute__((used, section(".limine_requests_end"), aligned(8)))
static volatile uint64_t limine_requests_end[] = {
    0xadc0e0531bb10d03, 0x9572709f31764c62
};

static tty_t terminals[2];
static uint32_t working_directories[2];
static editor_t editors[2];
static tty_t editor_screen;

static void render_terminal(struct limine_framebuffer *fb, unsigned int active, int refresh) {
    if (editors[active].active) {
        editor_draw(&editors[active], &editor_screen);
        console_display_render(fb, &editor_screen, active + 1, refresh);
    } else {
        console_display_render(fb, &terminals[active], active + 1, refresh);
    }
}

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static void serial_init(void) {
    const uint16_t port = 0x3f8;
    outb(port + 1, 0x00);
    outb(port + 3, 0x80);
    outb(port + 0, 0x01);
    outb(port + 1, 0x00);
    outb(port + 3, 0x03);
    outb(port + 2, 0xc7);
    outb(port + 4, 0x0b);
}

static void serial_write(const char *text) {
    while (*text) {
        if (*text == '\n') outb(0x3f8, '\r');
        outb(0x3f8, (uint8_t)*text++);
    }
}

void kernel_log(const char *text) { serial_write(text); }

__attribute__((noreturn)) void kernel_main(void) {
    /* Poll the PS/2 controller until interrupt handlers are available. */
    __asm__ volatile("cli");
    serial_init();
    serial_write("FluidOS kernel reached\n");
    gdt_init();
    serial_write(gdt_check() ? "GDT and TSS check passed\n" : "GDT and TSS check failed\n");
    interrupts_init();
    serial_write(interrupts_breakpoint_check() ? "Exception handler check passed\n" :
                 "Exception handler check failed\n");
    memory_init(memmap_request.response);
    heap_init(hhdm_request.response);
    user_init(hhdm_request.response);
    installer_init(executable_request.response);
    serial_write(heap_check() ? "Kernel heap check passed\n" : "Kernel heap check failed\n");
    ramfs_init();
    diskfs_init();
    serial_write(user_mount_programs() ? "Program filesystem mounted\n" :
                 "Program filesystem unavailable: /bin conflict\n");
    serial_write(diskfs_available() ? "Persistent data disk ready\n" : "Persistent data disk unavailable\n");
    if (diskfs_loaded()) serial_write("Persistent filesystem loaded\n");
    uint64_t first_page = pmm_allocate();
    uint64_t second_page = pmm_allocate();
    if (first_page && second_page && first_page != second_page &&
        pmm_release(first_page) && pmm_release(second_page)) {
        serial_write("Physical page allocator check passed\n");
    } else {
        serial_write("Physical page allocator check failed\n");
    }
    struct limine_framebuffer_response *response = framebuffer_request.response;
    if (!response || !response->framebuffer_count || !response->framebuffers ||
        !console_display_supported(response->framebuffers[0])) {
        serial_write("FluidOS: no supported 32-bit RGB framebuffer\n");
        for (;;) __asm__ volatile("cli; hlt");
    }
    struct limine_framebuffer *fb = response->framebuffers[0];
    unsigned int active = 0;
    for (unsigned int i = 0; i < 2; ++i) {
        ramfs_change_directory(RAMFS_ROOT, RAMFS_ROOT);
        tty_init(&terminals[i]);
        tty_write(&terminals[i], "FluidOS console\nType help for commands.\n");
        shell_prompt(&terminals[i]);
    }
    int gui_active = 1, gui_selected = 0;
    console_display_gui(fb, gui_selected);
    serial_write("GUI test opened\n");
    timer_start();
    for (;;) {
        key_event_t event;
        if (!keyboard_poll_event(&event)) {
            __asm__ volatile("hlt");
            continue;
        }
        if (gui_active) {
            if (event.kind == KEY_CHARACTER && (event.character == 'q' || event.character == 'Q')) {
                gui_active = 0;
                render_terminal(fb, active, 1);
            } else if (event.kind == KEY_ENTER) {
                gui_selected = !gui_selected;
                console_display_gui(fb, gui_selected);
            }
            continue;
        }
        if (event.alt && (event.kind == KEY_F1 || event.kind == KEY_F2)) {
            active = event.kind == KEY_F1 ? 0 : 1;
            render_terminal(fb, active, 1);
            continue;
        }
        if (event.alt) continue;
        if (editors[active].active) {
            editor_key(&editors[active], event);
            render_terminal(fb, active, !editors[active].active);
            continue;
        }
        if (event.ctrl) continue;
        tty_t *tty = &terminals[active];
        if (tty_handle_key(tty, event)) {
            char command[TTY_LINE_CAPACITY + 1];
            if (tty_read_line(tty, command, sizeof(command))) {
                serial_write("Command: ");
                serial_write(command);
                serial_write("\n");
                shell_execute(tty, &working_directories[active], &editors[active], command);
                shell_prompt(tty);
                if (gui_requested) {
                    gui_requested = 0;
                    gui_active = 1;
                    gui_selected = 0;
                    console_display_gui(fb, gui_selected);
                    continue;
                }
            }
        }
        render_terminal(fb, active, editors[active].active);
    }
}
