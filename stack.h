#ifndef SP_STACK_H
#define SP_STACK_H

#ifndef SPDEBUG_IMPLEMENTATION
	#define SPDEBUG_IMPLEMENTATION
#endif
#include "../spdebug2/spdebug.h"

#ifndef Stack_element_t
	#error "Stack element type not defined. Please define Stack_element_t"
	#define Stack_element_t int // to remve warnings in editor
#endif

#ifndef Stack_element_default_value
	#define Stack_element_default_value (Stack_element_t)0x6767676767676767;
#endif

#include <stdint.h>

typedef struct {
	uint64_t left_canary;
	size_t size;
	size_t capacity;
	char six_seven;
	Stack_element_t* real_data;
	Stack_element_t* data;
	uint64_t right_canary;
} Stack;

#define STACK_STRUCT_LEFT_CANARY 0xBEDAB0BAC0CA1DEDu
#define STACK_STRUCT_RIGHT_CANARY 0x902E120F00D70EA7
#define STACK_DATA_LEFT_CANARY 0xAB0719E7AB0719E7
#define STACK_DATA_RIGHT_CANARY 0xBEDACEBAD01BAEB

#define STACK_SIX_SEVEN 67

#define STACK_OK 0
#define STACK_ERR_OVERFLOW 1
#define STACK_ERR_EMPTY 2

int stack_free_guard_enabled = 0;
Stack* stack_free_guard_list[16] = {NULL};

void stack_free_guard_run();

void stack_validate(Stack* stk);

int stack_new(Stack** stkp, size_t capacity);

void stack_free(Stack** stkp);

int stack_empty(Stack* stk);

int stack_push(Stack* stk, Stack_element_t el);

int stack_pop(Stack* stk, Stack_element_t* el);

void stack_print_info(Stack* stk);

#ifdef SP_STACK_IMPLEMENTATION
#undef SP_STACK_IMPLEMENTATION

void stack_free_guard_run() {
	for (size_t i = 0; i < 16; i++) {
		Stack* stk = stack_free_guard_list[i];
		if (stk != NULL) {
			$warn("[stack free guard] Stack at %p was not freed manually. Libc will anyway free it automatically, but only at the exit.", stk);
		}
	}
}

static inline void stack_free_guard_add(Stack* stk) {
	for (size_t i = 0; i < 16; i++) {
		if (stack_free_guard_list[i] == NULL) {
			stack_free_guard_list[i] = stk;
			break;
		}
	}
}

static inline void stack_free_guard_pop(Stack* stk) {
	for (size_t i = 0; i < 16; i++) {
		if (stack_free_guard_list[i] == stk) {
			stack_free_guard_list[i] = NULL;
			break;
		}
	}
}

static inline void stack_free_guard_enable() {
	if (!stack_free_guard_enabled) {
		atexit(stack_free_guard_run);
		stack_free_guard_enabled = 1;
	}
}

static inline int stack_canary_compare(Stack_element_t elem, uint64_t canary) {
	return elem == (Stack_element_t)canary;
}

static inline Stack_element_t* stack_get_data_left_canary(Stack* stk) {
	assert(stk != NULL);

	return &stk->real_data[0];
}

static inline Stack_element_t* stack_get_data_right_canary(Stack* stk) {
	assert(stk != NULL);

	return &stk->real_data[stk->capacity + 1];
}

#define STACK_COLOR_KEY "\x1b[1;34m"
#define STACK_COLOR_VALUE "\x1b[1;33m"

static inline void print_stack_struct(Stack* stk) {
	assert(stk != NULL);

	$raw;
	$debug("Structure of stack %p:\n", stk);

	$debug(STACK_COLOR_KEY "left_canary: " COLOR_RESET STACK_COLOR_VALUE "%lx" COLOR_RESET "\n", stk->left_canary);
	$debug(STACK_COLOR_KEY "size: " COLOR_RESET STACK_COLOR_VALUE "%zu" COLOR_RESET "\n", stk->size);
	$debug(STACK_COLOR_KEY "capacity: " COLOR_RESET STACK_COLOR_VALUE "%zu" COLOR_RESET "\n", stk->capacity);
	$debug(STACK_COLOR_KEY "six_seven: " COLOR_RESET STACK_COLOR_VALUE "%hhd" COLOR_RESET "\n", stk->six_seven);
	$debug(STACK_COLOR_KEY "real_data: " COLOR_RESET STACK_COLOR_VALUE "%p" COLOR_RESET "\n", stk->real_data);
	$debug(STACK_COLOR_KEY "data: " COLOR_RESET STACK_COLOR_VALUE "%p" COLOR_RESET "\n", stk->data);
	$debug(STACK_COLOR_KEY "right_canary: " COLOR_RESET STACK_COLOR_VALUE "%lx" COLOR_RESET "\n", stk->right_canary);

	$debug("End of stack structure.");

	$endraw;
}

void print_stack_info(Stack* stk) {
	assert(stk != NULL);

	print_stack_struct(stk);
	$xdi(*stk);
	$xdv(stk->real_data, (stk->capacity + 2) * sizeof(Stack_element_t));
}

static inline void stack_validator_check_func(Stack* stk, int boolean_expression, const char* boolean_expression_text, const char* comment) {
	if (!boolean_expression) {
		$fatal("[stack_validator_check] Check failed at stack %p", stk);
		if (comment) {
			$fatal("[stack_validator_check]     Check comment: " COLOR_DEBUG "%s" COLOR_RESET, comment);
		}
		$fatal("[stack_validator_check]     Expression: " COLOR_ERROR "%s" COLOR_RESET, boolean_expression_text);
		$fatal("[stack_validator_check]     Expression value: %d", boolean_expression);
		
		print_stack_info(stk);
		
		$fatal("Terminating...");
		abort();
	}
	return;
}

#define stack_validator_check(stk, expr, comment) stack_validator_check_func((stk), (expr), #expr, comment);

void stack_validate(Stack* stk) {
	stack_validator_check(stk, stk != NULL, "Pointer is invalid");
	stack_validator_check(stk, stk->data != NULL, "Stack data pointer is invalid");
	stack_validator_check(stk, stk->real_data != NULL, "Stack data pointer is invalid");
	stack_validator_check(stk, stk->real_data + 1 == stk->data, "Stack data pointer offset is incorrect");

	stack_validator_check(stk, stk->size <= stk->capacity, "Stack data size is greater than its capacity");
	stack_validator_check(stk, stk->six_seven == STACK_SIX_SEVEN, "Internal constant in stack structure is corrupted");

	stack_validator_check(stk, stk->left_canary == STACK_STRUCT_LEFT_CANARY, "Stack structure left canary is corrupted");
	stack_validator_check(stk, stk->right_canary == STACK_STRUCT_RIGHT_CANARY, "Stack structure right canary is corrupted");

	Stack_element_t data_left_canary_value = *stack_get_data_left_canary(stk);
	Stack_element_t data_right_canary_value = *stack_get_data_right_canary(stk);
	
	stack_validator_check(stk, stack_canary_compare(data_left_canary_value, STACK_DATA_LEFT_CANARY), "Data left canary is corrupted");
	stack_validator_check(stk, stack_canary_compare(data_right_canary_value, STACK_DATA_RIGHT_CANARY), "Data right canary is corrupted");
	return;
}


int stack_new(Stack** stkp, size_t capacity) {
	assert(stkp != NULL);

	if (*stkp != NULL) {
		$warn("[stack_new] pointer to new stack pointer is not null. You might have overwritten an existing stack.");
	}
	
	Stack_element_t* real_data = calloc(capacity + 2, sizeof(Stack_element_t));
	if (!real_data) {
		int error = $errno;
		$err("Couldn't allocate memory for stack data");
		return -error;
	}
	
	Stack* stk = calloc(1, sizeof(Stack));
	if (!stk) {
		int error = $errno;
		$err("[stack_new] Couldn't allocate memory for stack structure.");
		free(real_data);
		return -error;
	}

	stk->size = 0;
	stk->capacity = capacity;
	stk->real_data = real_data;
	stk->data = real_data + 1;
	stk->six_seven = STACK_SIX_SEVEN;
	stk->left_canary = STACK_STRUCT_LEFT_CANARY;
	stk->right_canary = STACK_STRUCT_RIGHT_CANARY;

	*stack_get_data_left_canary(stk) = STACK_DATA_LEFT_CANARY;
	*stack_get_data_right_canary(stk) = STACK_DATA_RIGHT_CANARY;

	for (size_t i = 0; i < capacity; i++) {
		stk->data[i] = Stack_element_default_value;
	}

	stack_free_guard_enable();
	stack_free_guard_add(stk);

	$debug("[stack_new] New stack created at %p with capacity %zu. Real data: %p, data with offset: %p, element size: %zu", stk, capacity, stk->real_data, stk->data, sizeof(Stack_element_t));

	*stkp = stk;
	return 0;
}


void stack_free(Stack** stkp) {
	assert(stkp != NULL);
	Stack* stk = *stkp;

	#ifdef SP_STACK_ALWAYS_VALIDATE
		stack_validate(stk);
	#endif

	if (stk == NULL) {
		$warn("[stack_free] Attempt to double free stack at %p", stkp);
		return;
	}
	
	free(stk->real_data);
	$errno;
	free(stk);
	$errno;

	stack_free_guard_pop(stk);

	*stkp = NULL;

	$debug("[stack_new] Stack at %p freed", stk);

	return;
}

int stack_empty(Stack* stk) {
	assert(stk != NULL);

	#ifdef SP_STACK_ALWAYS_VALIDATE
		stack_validate(stk);
	#endif
	
	return stk->size == 0;
}

int stack_push(Stack* stk, Stack_element_t elem) {
	assert(stk != NULL);

	#ifdef SP_STACK_ALWAYS_VALIDATE
		stack_validate(stk);
	#endif

	if (stk->capacity < stk->size + 1) {
		// Overflow
		$err("[stack_push] No space left on stack %p (size: %zu, capacity: %zu)", stk, stk->size, stk->capacity);
		return STACK_ERR_OVERFLOW;
	}

	stk->data[stk->size] = elem;
	stk->size += 1;
	
	return STACK_OK;
}

int stack_pop(Stack* stk, Stack_element_t* elem) {
	assert(stk != NULL);
	assert(elem != NULL);

	#ifdef SP_STACK_ALWAYS_VALIDATE
		stack_validate(stk);
	#endif

	if (stk->size == 0) {
		$err("[stack_pop] Stack %p is empty (size: %zu, capacity: %zu)");
		return STACK_ERR_EMPTY;
	}

	stk->size -= 1;
	memcpy(elem, &stk->data[stk->size], sizeof(Stack_element_t));
	stk->data[stk->size] = Stack_element_default_value;

	return STACK_OK;
}

#endif

#endif
