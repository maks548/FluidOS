#ifndef FLUIDOS_INSTALLER_H
#define FLUIDOS_INSTALLER_H
#include "limine.h"
#include "tty.h"
void installer_init(const struct limine_executable_file_response *kernel);
void installer_command(tty_t *tty, const char *args);
#endif
