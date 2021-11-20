#include <sys/select.h>
#include <log.h>

int select(int n, fd_set *restrict rfds, fd_set *restrict wfds, fd_set *restrict efds, struct timeval *restrict tv)
{
    PANIC("Unimplemented!!");
    return -1;
}