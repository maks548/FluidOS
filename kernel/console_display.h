#ifndef FLUIDOS_CONSOLE_DISPLAY_H
#define FLUIDOS_CONSOLE_DISPLAY_H
#include "limine.h"
#include "tty.h"

int console_display_supported(const struct limine_framebuffer *framebuffer);
void console_display_gui(struct limine_framebuffer *framebuffer, int selected);
void console_display_render(struct limine_framebuffer *framebuffer,
                            const tty_t *tty, unsigned int number, int refresh);
#endif
