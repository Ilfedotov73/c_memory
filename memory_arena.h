#pragma once

#include <stdint.h>
#include <stddef.h>

typedef struct {
  size_t  capacity_;
  size_t  prev_offset_;
  size_t  current_offset_;
  uint8_t *buffer_;
} Arena;

void *arena_alloc(Arena *a, size_t nbytes);

void arena_init(Arena *a, void *buffer, size_t capacity);

void arena_init_allocate(Arena *a, size_t capacity);

#include <stdbool.h>

void arena_free_all(Arena *a, bool arena_is_allocate);

void arena_reset(Arena *a);

void *arena_resize(Arena *a, void *ptr, size_t ptr_size, size_t new_size);

typedef struct {
  Arena *a_;
  size_t prev_offset_;
  size_t curr_offset_;
}  TempArenaMemory;

TempArenaMemory temp_arena_memory_make(Arena *a);

void temp_arena_memory_rollback(TempArenaMemory temp);