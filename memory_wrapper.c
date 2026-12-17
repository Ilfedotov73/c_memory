#include "memory_wrapper.h"

#ifdef IS_WINDOWS
  #include <malloc.h>
#endif
#ifdef IS_POSIX
#define _POSIX_C_SOURCE 200809L
  #include <stdlib.h>
#endif

void *do_allocate(size_t size, size_t alignment) {
  if (alignment == 0 || (alignment & (alignment - 1)) != 0) 
    return NULL;
#if defined(IS_WINDOWS)
  return _aligned_malloc(size, alignment);
#elif defined(IS_POSIX)
  void *ptr;
  if (alignment < sizeof(void *))
    return malloc(size);
  if (posix_memalign(&ptr, alignment, size) != 0)
    return NULL;
  return ptr;
#else 
  #include <stdlib.h>
  return malloc(size);
#endif 
}

void do_deallocate(void *ptr) {
  if (!ptr)
    return;
#if defined(IS_WINDOWS)
  _aligned_free(ptr);
#else
  free(ptr);
#endif
}