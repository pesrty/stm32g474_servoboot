#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>

#ifndef S_IFCHR
#define S_IFCHR 0020000U
#endif

extern uint8_t _end;
extern uint8_t _estack;

void *_sbrk(int incr);
int _close(int file);
int _fstat(int file, struct stat *st);
int _isatty(int file);
int _lseek(int file, int ptr, int dir);
int _read(int file, char *ptr, int len);
int _write(int file, const char *ptr, int len);
void _kill(int pid, int sig);
int _getpid(void);

static uint8_t *s_heap_end = NULL;

void *_sbrk(int incr)
{
    if (s_heap_end == NULL) {
        s_heap_end = &_end;
    }

    uint8_t *prev_heap_end = s_heap_end;
    if ((s_heap_end + incr) > &_estack) {
        return (void *)-1;
    }

    s_heap_end += incr;
    return (void *)prev_heap_end;
}

int _close(int file)
{
    (void)file;
    return -1;
}

int _fstat(int file, struct stat *st)
{
    (void)file;
    if (st != NULL) {
        st->st_mode = S_IFCHR;
    }
    return 0;
}

int _isatty(int file)
{
    (void)file;
    return 1;
}

int _lseek(int file, int ptr, int dir)
{
    (void)file;
    (void)ptr;
    (void)dir;
    return 0;
}

int _read(int file, char *ptr, int len)
{
    (void)file;
    (void)ptr;
    (void)len;
    return 0;
}

int _write(int file, const char *ptr, int len)
{
    (void)file;
    (void)ptr;
    return len;
}

void _kill(int pid, int sig)
{
    (void)pid;
    (void)sig;
}

int _getpid(void)
{
    return 1;
}
