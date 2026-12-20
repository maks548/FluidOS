#ifndef FLUIDOS_USER_H
#define FLUIDOS_USER_H
#include "interrupts.h"
#include "limine.h"
#include "tty.h"
void user_init(const struct limine_hhdm_response *hhdm);
int user_mount_programs(void);
int user_run_path(tty_t *tty, uint32_t cwd, const char *path);
int user_spawn_path(tty_t *tty, uint32_t cwd, const char *path);
void user_start_queue(tty_t *tty);
void user_process_list(tty_t *tty);
void user_process_wait(tty_t *tty, const char *args);
struct exception_frame *user_save_context(const struct exception_frame *frame);
struct exception_frame *user_dispatch_frame(struct exception_frame *frame, int rotate);
void user_syscall(struct exception_frame *frame);
void user_fault(struct exception_frame *frame);
void user_timer_tick(void);
#endif
