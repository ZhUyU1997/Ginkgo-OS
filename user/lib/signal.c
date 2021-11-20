#include <signal.h>
#include <errno.h>
#include <log.h>

sighandler_t signal(int __sig, sighandler_t __handler)
{
    errno = SIG_ERR;
    PANIC("Unimplemented!!");
    return NULL;
}