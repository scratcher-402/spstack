#ifndef SP_STACK_H
#define SP_STACK_H

#define SPDEBUG_IMPLEMENTATION
#include "../spdebug2/spdebug.h"

#ifndef Stack_element_t
	#error "Stack element type not defined. Please define Stack_element_t"
	#define Stack_element_t int // to remve warnings in editor
#endif

typedef struct {
	size_t size;
	size_t capacity;
	Stack_element_t* data;
} Stack;

#define STACK_OK 0
#define STACK_ERR_OVERFLOW 1
#define STACK_ERR_EMPTY 2

int stack_validate(Stack* stack);

int stack_new(Stack** stkp, size_t capacity);

void stack_free(Stack** stkp);

int stack_empty(Stack* stk);

int stack_push(Stack* stk, Stack_element_t el);

int stack_pop(Stack* stk, Stack_element_t* el);

#ifdef SP_STACK_IMPLEMENTATION
#undef SP_STACK_IMPLEMENTATION

int stack_new(Stack** stkp, size_t capacity) {
	assert(stkp != 0);
	
	Stack_element_t* data = calloc(capacity, sizeof(Stack_element_t));
	if (!data) {
		int error = $errno;
		$err("Couldn't allocate memory for stack data");
		return -error;
	}
	
	Stack* stk = calloc(1, sizeof(Stack));
	if (!stk) {
		int error = $errno;
		$err("[stack_new] Couldn't allocate memory for stack structure.");
		return -error;
	}

	stk->size = 0;
	stk->capacity = capacity;
	stk->data = data;

	$debug("[stack_new] New stack created at %p with capacity %zu", stk, capacity);

	*stkp = stk;
	return 0;
}


void stack_free(Stack** stkp) {
	assert(stkp != NULL);
	Stack* stk = *stkp;

	if (stk == NULL) {
		$warn("[stack_free] Attempt to double free stack at %p", stkp);
		return;
	}
	
	free(stk->data);
	free(stk);

	$debug("[stack_new] Stack at %p freed", stk);

	return;
}

int stack_empty(Stack* stk) {
	assert(stk != NULL);

	return stk->size == 0;
}

int stack_push(Stack* stk, Stack_element_t elem) {
	assert(stk != NULL);

	if (stk->capacity < stk->size + 1) {
		// Overflow
		$err("[stack_push] No space left on stack %p (size: %zu, capacity: %zu)", stk, stk->size, stk->capacity);
		return STACK_ERR_OVERFLOW;
	}

	stk->size += 1;
	stk->data[stk->size] = elem;

	return STACK_OK;
}

int stack_pop(Stack* stk, Stack_element_t* elem) {
	assert(stk != NULL);
	assert(elem != NULL);

	if (stk->size == 0) {
		$err("[stack_pop] Stack %p is empty (size: %zu, capacity: %zu)");
		return STACK_ERR_EMPTY;
	}

	memcpy(elem, &stk->data[stk->size], sizeof(Stack_element_t));
	stk->size -= 1;

	return STACK_OK;
}

#endif

#endif
