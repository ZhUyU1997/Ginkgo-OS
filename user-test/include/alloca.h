#pragma once

#include <stddef.h>

static void *alloca(size_t size)
{
    return __builtin_alloca(size);
}