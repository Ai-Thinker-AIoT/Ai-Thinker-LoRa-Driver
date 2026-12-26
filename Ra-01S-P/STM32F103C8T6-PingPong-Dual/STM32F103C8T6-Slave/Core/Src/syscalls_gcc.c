/* Minimal newlib syscall retarget for GNU Arm GCC (bare-metal STM32). */
#include <sys/stat.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>

/* ARMCC prebuilt libraries reference the ARM stdio stream object __stdout. */
FILE __stdout;

extern char end;
extern char _estack;
static char *g_heap_end;

void *_sbrk(int incr)
{
    char *prev;
    if (!g_heap_end) g_heap_end = &end;
    if (g_heap_end + incr > &_estack - 0x400) {
        errno = ENOMEM;
        return (void *)-1;
    }
    prev = g_heap_end;
    g_heap_end += incr;
    return prev;
}

int _close(int fd) { (void)fd; return -1; }
int _fstat(int fd, struct stat *st) { (void)fd; if (st) st->st_mode = S_IFCHR; return 0; }
int _isatty(int fd) { (void)fd; return 1; }
int _lseek(int fd, int ptr, int dir) { (void)fd; (void)ptr; (void)dir; return 0; }
int _read(int fd, char *ptr, int len) { (void)fd; (void)ptr; (void)len; return 0; }
int _write(int fd, char *ptr, int len) { (void)fd; (void)ptr; return len; }
int _kill(int pid, int sig) { (void)pid; (void)sig; errno = EINVAL; return -1; }
int _getpid(void) { return 1; }
void _exit(int status) { (void)status; while (1) { } }
