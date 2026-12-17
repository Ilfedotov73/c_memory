#pragma once

#include <stddef.h>

void *do_allocate(size_t size, size_t alignment);

void do_deallocate(void *ptr);