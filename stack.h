#ifndef SP_STACK_H
#define SP_STACK_H

#include "lib/spdebug2/spdebug.h"

#ifdef EDITOR
	#define Stack_element_t int
	#define SP_STACK_IMPLEMENTATION
	#define SP_STACK_ALWAYS_VALIDATE
#endif

#ifndef Stack_element_t
	#error "Stack element type not defined. Please define Stack_element_t"
	#define Stack_element_t int // to remve warnings in editor
#endif

#include <stdint.h>

typedef struct {
	uint64_t left_canary;
	size_t size;
	size_t capacity;
	size_t max_capacity;
	char six_seven;
	Stack_element_t* real_data;
	Stack_element_t* data;
	uint64_t right_canary;
} Stack;

static const uint64_t STACK_STRUCT_LEFT_CANARY = 0xBEDAB0BAC0CA1DEDu; 
static const uint64_t STACK_STRUCT_RIGHT_CANARY = 0x902E120F00D70EA7u;
static const uint8_t STACK_DATA_LEFT_CANARY[8] = {0xE7, 0x19, 0x07, 0xAB, 0xE7, 0x19, 0x07, 0xAB};
static const uint8_t STACK_DATA_RIGHT_CANARY[8] = {0xB0, 0xAE, 0x1B, 0xD0, 0xBA, 0xCE, 0xDA, 0xBE};

#define STACK_SIX_SEVEN 67

// TODO: replace with enum
#define STACK_OK 0
#define STACK_ERR_OVERFLOW 1
#define STACK_ERR_EMPTY 2

typedef void (*StackElementPrinter_t)(size_t index, Stack_element_t* elem);

void stack_free_guard_run();

void stack_validate(Stack* stk);

int stack_new(Stack** stkp, size_t capacity, size_t max_capacity);

void stack_free(Stack** stkp);

int stack_empty(Stack* stk);

int stack_push(Stack* stk, Stack_element_t el);

int stack_pop(Stack* stk, Stack_element_t* el);

int stack_top(Stack* stk, Stack_element_t* el);

void stack_print(Stack* stk, StackElementPrinter_t printer);

void stack_print_info(Stack* stk);

#endif

#ifdef SP_STACK_IMPLEMENTATION

static int stack_free_guard_enabled = 0;
static Stack* stack_free_guard_list[16] = {NULL};

#define stack_min(a, b) ((a) < (b)) ? (a) : (b)

static const size_t stack_data_canary_size = stack_min(sizeof(Stack_element_t), sizeof(uint64_t));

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

static inline int stack_cmp_data_left_canary(Stack* stk) {
	assert(stk != NULL);

	return !memcmp(&stk->real_data[0], &STACK_DATA_LEFT_CANARY, stack_data_canary_size);
}

static inline int stack_cmp_data_right_canary(Stack* stk) {
	assert(stk != NULL);

	return !memcmp(&stk->real_data[stk->capacity + 1], &STACK_DATA_RIGHT_CANARY, stack_data_canary_size);
}

static inline void stack_set_data_left_canary(Stack* stk) {
	assert(stk != NULL);

	memcpy(&stk->real_data[0], &STACK_DATA_LEFT_CANARY, stack_data_canary_size);
}

static inline void stack_set_data_right_canary(Stack* stk) {
	assert(stk != NULL);

	memcpy(&stk->real_data[stk->capacity + 1], &STACK_DATA_RIGHT_CANARY, stack_data_canary_size);
}

static inline void stack_set_default_value(Stack_element_t* elem) {
	#ifdef STACK_ELEMENT_DEFAULT_VALUE
		*elem = STACK_ELEMENT_DEFAULT_VALUE;
	#else
		memset(elem, 0x67, sizeof(Stack_element_t));
	#endif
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

void stack_print_info(Stack* stk) {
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
		
		stack_print_info(stk);
		
		$fatal("Terminating...");
		abort();
	}
	return;
}

#define stack_validator_check(stk, expr, comment) stack_validator_check_func((stk), (expr), #expr, comment);

void stack_validate(Stack* stk) {
	// TODO: Add hashing
	stack_validator_check(stk, stk != NULL, "Pointer is invalid");
	stack_validator_check(stk, stk->data != NULL, "Stack data pointer is invalid");
	stack_validator_check(stk, stk->real_data != NULL, "Stack data pointer is invalid");
	stack_validator_check(stk, stk->real_data + 1 == stk->data, "Stack data pointer offset is incorrect");

	stack_validator_check(stk, stk->size <= stk->capacity, "Stack data size is greater than its capacity");
	stack_validator_check(stk, stk->six_seven == STACK_SIX_SEVEN, "Internal constant in stack structure is corrupted");

	stack_validator_check(stk, stk->left_canary == STACK_STRUCT_LEFT_CANARY, "Stack structure left canary is corrupted");
	stack_validator_check(stk, stk->right_canary == STACK_STRUCT_RIGHT_CANARY, "Stack structure right canary is corrupted");
		
	stack_validator_check(stk, stack_cmp_data_left_canary(stk), "Data left canary is corrupted");
	stack_validator_check(stk, stack_cmp_data_right_canary(stk), "Data right canary is corrupted");
	return;
}


int stack_new(Stack** stkp, size_t capacity, size_t max_capacity) {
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
	stk->max_capacity = max_capacity;
	stk->real_data = real_data;
	stk->data = real_data + 1;
	stk->six_seven = STACK_SIX_SEVEN;
	stk->left_canary = STACK_STRUCT_LEFT_CANARY;
	stk->right_canary = STACK_STRUCT_RIGHT_CANARY;

	stack_set_data_left_canary(stk);
	stack_set_data_right_canary(stk);

	for (size_t i = 0; i < capacity; i++) {
		stack_set_default_value(&stk->data[i]);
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

	$debug("[stack_new] Stack at %p freed", stk);
	stack_free_guard_pop(stk);
	free(stk);
	$errno;

	*stkp = NULL;
	return;
}

int stack_empty(Stack* stk) {
	assert(stk != NULL);

	#ifdef SP_STACK_ALWAYS_VALIDATE
		stack_validate(stk);
	#endif
	
	return stk->size == 0;
}

int stack_realloc(Stack* stk) {
	assert(stk != NULL);

	if (stk->capacity <= stk->size && stk->capacity * 2 <= stk->max_capacity) {
		Stack_element_t* new_real_data = reallocarray(stk->real_data, stk->capacity * 2 + 2, sizeof(Stack_element_t));
		if (new_real_data == NULL) {
			$errno;
			$err("[stack_realloc] Failed to reallocate stack data. Stack capacity not changed.");

			return -errno;
		}

		$debug("realloc %zu -> %zu", stk->capacity, stk->capacity * 2);

		stk->real_data = new_real_data;
		stk->data = new_real_data + 1;
		stk->capacity *= 2;

		for (size_t i = stk->size; i < stk->capacity; i++) {
			stack_set_default_value(&stk->data[i]);
		}

		stack_set_data_right_canary(stk);
	}
	
	return 0;
}

int stack_push(Stack* stk, Stack_element_t elem) {
	assert(stk != NULL);

	#ifdef SP_STACK_ALWAYS_VALIDATE
		stack_validate(stk);
	#endif

	int err = stack_realloc(stk);
	if (err) return err;
	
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
		$err("[stack_pop] Stack %p is empty (size: %zu, capacity: %zu)", stk, stk->size, stk->capacity);
		return STACK_ERR_EMPTY;
	}

	stk->size -= 1;
	memcpy(elem, &stk->data[stk->size], sizeof(Stack_element_t));
	stack_set_default_value(&stk->data[stk->size]);

	return STACK_OK;
}

int stack_top(Stack* stk, Stack_element_t* elem) {
	assert(stk != NULL);
	assert(elem != NULL);

	#ifdef SP_STACK_ALWAYS_VALIDATE
	stack_validate(stk);
	#endif

	if (stk->size == 0) {
		$err("[stack_top] Stack %p is empty (size: %zu, capacity: %zu)", stk, stk->size, stk->capacity);
		return STACK_ERR_EMPTY;
	}

	memcpy(elem, &stk->data[stk->size], sizeof(Stack_element_t));

	return STACK_OK;
}

void stack_print(Stack* stk, StackElementPrinter_t printer) {
	assert(stk != NULL);
	assert(printer != NULL);

	#ifdef SP_STACK_ALWAYS_VALIDATE
	stack_validate(stk);
	#endif

	printf(" --- [Stack at %p, size %zu, capacity %zu] ---\n", stk, stk->size, stk->capacity);

	if (stk->size == 0) {
		printf("   (stack is empty)\n");
	} else {
		for (size_t i = 0; i < stk->size; i++) {
			printer(i, &stk->data[i]);
		}
	}

	printf(" --- [End of stack] ---\n");
}

#undef stack_min

#endif
