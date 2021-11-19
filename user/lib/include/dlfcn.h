#pragma once

#include <log.h>

/* The MODE argument to `dlopen' contains one of the following: */
#define RTLD_LAZY	0x00001	/* Lazy function call binding.  */
#define RTLD_NOW	0x00002	/* Immediate function call binding.  */
#define	RTLD_BINDING_MASK   0x3	/* Mask of binding time value.  */
#define RTLD_NOLOAD	0x00004	/* Do not load the object.  */
#define RTLD_DEEPBIND	0x00008	/* Use deep binding.  */

/* If the following bit is set in the MODE argument to `dlopen',
   the symbols of the loaded object and its dependencies are made
   visible as if the object were linked directly into the program.  */
#define RTLD_GLOBAL	0x00100

/* Unix98 demands the following flag which is the inverse to RTLD_GLOBAL.
   The implementation does this by default and so we can define the
   value to zero.  */
#define RTLD_LOCAL	0

/* Do not delete object when closed.  */
#define RTLD_NODELETE	0x01000

static void *dlopen(const char *__file, int __mode)
{
    PANIC("Unimplemented!!");
    return NULL;
}
static void *dlsym(void *__restrict __handle,
                   const char *__restrict __name)
{
    PANIC("Unimplemented!!");
    return NULL;
}
static int dlclose(void *__handle)
{
    PANIC("Unimplemented!!");
    return 0;
}
static char *dlerror(void)
{
    PANIC("Unimplemented!!");
    return NULL;
}