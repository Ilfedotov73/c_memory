#include "memory_stack.h"
#include "memory_wrapper.h"
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static inline uintptr_t align_forward(uintptr_t ptr, size_t header_size) {
  uintptr_t mask = (uintptr_t)(_Alignof(max_align_t)) - 1;
  
  uintptr_t header = (uintptr_t)header_size;
#if defined _ARCH32
  if (ptr > UINTPTR_MAX - mask || header > UINTPTR_MAX - mask) 
    return UINTPTR_MAX;
#endif
  
  return (ptr + header + mask) & ~mask;
}

static inline bool ptr_inside_stack_check(Stack *s, void *ptr) {
  if (!s->buffer_ || !ptr)
    return false;

  uintptr_t current_ptr = (uintptr_t)ptr;
  return (current_ptr >= (uintptr_t)s->buffer_ && 
    current_ptr - (uintptr_t)s->buffer_ < s->capacity_) ? true : false;
}

void *stack_alloc(Stack *s, size_t nbytes) { 
  if (!s || !s->buffer_ || !s->capacity_)
    return NULL;
  
  uintptr_t current_ptr = (uintptr_t)s->buffer_ + (uintptr_t)s->offset_;
  uintptr_t aligned_ptr = align_forward(current_ptr, sizeof(Header));

  size_t adjustment = (size_t)(aligned_ptr - current_ptr);

  if (adjustment <= s->capacity_ && nbytes <= s->capacity_ - s->offset_ - adjustment ) {
    Header *header = (Header *)(aligned_ptr - sizeof(Header));
    header->adjustment_ = (uint8_t)adjustment;
    
    s->offset_ += adjustment + nbytes;
    return memset((void *)aligned_ptr, 0, nbytes);
  }
    return NULL;
}

void *stack_resize(Stack *s, void *ptr, size_t ptr_size, size_t new_size) {
  if (!s || !s->buffer_ || !s->capacity_ || !ptr)
    return NULL;
  
  uint8_t *aligned_ptr = (uint8_t *)ptr;

  if (!aligned_ptr || !ptr_size)
    return stack_alloc(s, new_size);
  
  if (!ptr_inside_stack_check(s, ptr))
    return NULL;

  uintptr_t current_ptr = (uintptr_t)aligned_ptr;
  size_t offset = (size_t)(aligned_ptr - s->buffer_);
  uintptr_t next_aligned_ptr = align_forward(current_ptr + ptr_size, sizeof(Header));
  size_t adjustment = (size_t)(next_aligned_ptr - current_ptr) - sizeof(Header);

 if (new_size <= adjustment) {
    if (offset + ptr_size == s->offset_)
      s->offset_ = offset + new_size;

    if (new_size > ptr_size)
      memset(aligned_ptr + ptr_size, 0, new_size - ptr_size);

    return (void *)aligned_ptr;
  }

  void *new_ptr = stack_alloc(s, new_size);
  if (!new_ptr || !ptr_inside_stack_check(s, new_ptr))
    return NULL;

  size_t copy_size = ptr_size < new_size ? ptr_size : new_size;
  memmove(new_ptr, aligned_ptr, copy_size);
  return new_ptr;
}

void stack_free(Stack *s, void *ptr) {
  if (!s || !s->buffer_ || !ptr || ptr_inside_stack_check(s, ptr))
    return;

  uintptr_t start = (uintptr_t)s->buffer_, 
            end = start + (uintptr_t)s->capacity_, 
            current_ptr = (uintptr_t)ptr;

  if (!(start <= current_ptr && current_ptr < end))
    return;
  
  if (current_ptr >= start + (uintptr_t)s->offset_)
    return;

  Header *header = (Header *)(current_ptr - sizeof(Header));
  size_t prev_offset = (size_t)(current_ptr - (uintptr_t)header->adjustment_ - start);
  s->offset_ = prev_offset;
}

void stack_init(Stack *s, void *buffer, size_t capacity) {
  if (!s || !buffer)
    return;
  
  s->buffer_ = (uint8_t *)buffer;
  s->capacity_ = capacity;
  s->offset_ = 0;
}

void stack_init_alloc(Stack *s, size_t capacity) {
  if (!s)
    return;
  s->buffer_ = (uint8_t *)do_allocate(capacity, sizeof(char *));
  s->capacity_ = (s->buffer_) ? capacity : 0;
  s->offset_ = 0;
}

void stack_free_all(Stack *s, bool is_allocator_usage) {
  if (!s)
    return;
  
  if (is_allocator_usage)
    do_deallocate(s->buffer_);
  s->buffer_ = NULL;
  s->capacity_ = 0;
  s->offset_ = 0;
}