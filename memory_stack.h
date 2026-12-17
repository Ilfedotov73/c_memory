#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct {
  uint8_t *buffer_;
  size_t capacity_;
  size_t offset_;
} Stack;

typedef struct {
  uint8_t adjustment_;
} Header;

void *stack_alloc(Stack *s, size_t nbytes);

void stack_init(Stack *s, void *buffer, size_t capacity);

void stack_init_alloc(Stack *s, size_t capacity);

#include <stdbool.h>

void stack_free_all(Stack *s, bool is_allocator_usage);

void stack_free(Stack *s, void *ptr);

void *stack_resize(Stack *s, void *ptr, size_t ptr_size, size_t new_size);