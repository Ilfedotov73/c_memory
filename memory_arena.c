#include "memory_arena.h"
#include "memory_wrapper.h"
#include <string.h>
#include <stdint.h>

static inline uintptr_t align_forward(uintptr_t ptr) {
  uintptr_t mask = (uintptr_t)(_Alignof(max_align_t)) - 1;
#if defined _ARCH32
  if (ptr > UINTPTR_MAX - mask) 
    return UINTPTR_MAX;
#endif
  return (ptr + mask) & ~mask;
}

static inline bool ptr_inside_arena_check(Arena *a, void *ptr) {
  if (!a || !a->buffer_ || !ptr)
    return false;

  uintptr_t current_ptr = (uintptr_t)ptr;
  return (current_ptr >= (uintptr_t)a->buffer_ && 
    current_ptr - (uintptr_t)a->buffer_ < a->capacity_) ? true : false;
}

void *arena_alloc(Arena *a, size_t nbytes) {
  if (!a || !a->buffer_ || !a->capacity_) 
    return NULL;

  uintptr_t current_ptr = (uintptr_t)a->buffer_ + (uintptr_t)a->current_offset_;
  uintptr_t offset = align_forward(current_ptr) - (uintptr_t)a->buffer_;

  if (offset <= a->capacity_ && nbytes <= a->capacity_ - offset) {
    void *ptr = &a->buffer_[offset];
    a->prev_offset_ = offset;
    a->current_offset_ = offset + nbytes;
    memset(ptr, 0, nbytes);
    return ptr;
  }
  return NULL;
}

void *arena_resize(Arena *a, void *ptr, size_t ptr_size, size_t new_size) {
  if (!a || !a->buffer_ || !a->capacity_ || !ptr) 
    return NULL;
  
  uint8_t *byte_ptr = (uint8_t *)ptr;
  
  if (!byte_ptr || !ptr_size) 
    return arena_alloc(a, new_size);

  if (!ptr_inside_arena_check(a, ptr))
    return NULL;

  if (a->buffer_ + a->prev_offset_ == byte_ptr) {
    if (new_size > a->capacity_ - a->prev_offset_)
      return NULL;

    if (new_size > ptr_size)
       memset(&byte_ptr[ptr_size], 0, new_size-ptr_size);
      
    a->current_offset_ = a->prev_offset_ + new_size;
    return byte_ptr;
  }

  void *new_ptr = arena_alloc(a, new_size);
  if (!new_ptr || !ptr_inside_arena_check(a, new_ptr))
    return NULL;
      
  size_t copy_size = ptr_size < new_size ? ptr_size : new_size;
  memmove(new_ptr, byte_ptr, copy_size);
  return new_ptr;
}

void arena_free_all(Arena *a, bool is_allocator_usage) {
  if (!a)
    return;
  
  if (is_allocator_usage)
    do_deallocate(a->buffer_);
  a->buffer_ = NULL;
  a->capacity_ = 0;
  a->current_offset_ = 0;
  a->prev_offset_ = 0;
}

void arena_reset(Arena *a) {
  if (!a)
    return;

  a->current_offset_ = 0;
  a->prev_offset_ = 0;
}

void arena_init(Arena *a, void *buffer, size_t capacity) {
  if (!a || !buffer)
    return;

  a->buffer_ = (uint8_t*)buffer;
  a->capacity_ = capacity;
  a->prev_offset_ = 0;
  a->current_offset_ = 0;
}

void arena_init_allocate(Arena *a, size_t capacity) {
  if (!a)
    return;
  
  a->buffer_ = (uint8_t*)do_allocate(capacity, _Alignof(max_align_t));
  a->capacity_ = (a->buffer_) ? capacity : 0;
  a->prev_offset_ = 0;
  a->current_offset_ = 0;
}

TempArenaMemory temp_arena_memory_make(Arena *a) {
  TempArenaMemory temp_a;
  temp_a.a_ = a;
  temp_a.prev_offset_ = a->prev_offset_;
  temp_a.curr_offset_ = a->current_offset_;
  return temp_a;
}

void temp_arena_memory_rollback(TempArenaMemory temp) {
  temp.a_->prev_offset_ = temp.prev_offset_;
  temp.a_->current_offset_ = temp.curr_offset_;
}