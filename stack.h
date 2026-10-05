#ifndef SP_STACK_H
#define SP_STACK_H

#define SPDEBUG_IMPLEMENTATION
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

void stack_validate(Stack* stk);

int stack_new(Stack** stkp, size_t capacity);

void stack_free(Stack** stkp);

int stack_empty(Stack* stk);

int stack_push(Stack* stk, Stack_element_t el);

int stack_pop(Stack* stk, Stack_element_t* el);

#ifdef SP_STACK_IMPLEMENTATION
#undef SP_STACK_IMPLEMENTATION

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

static inline void stack_validator_check_func(Stack* stk, int boolean_expression, const char* boolean_expression_text, const char* comment) {
	if (!boolean_expression) {
		$fatal("[stack_validator_check] Check failed at stack %p", stk);
		if (comment) {
			$fatal("[stack_validator_check]     Check comment: %s", comment);
		}
		$fatal("[stack_validator_check]     Expression: %s", boolean_expression_text);
		$fatal("[stack_validator_check]     Expression value: %d", boolean_expression);
		
		$xdi(*stk);
		$xdv(stk->real_data, (stk->capacity + 2) * sizeof(Stack_element_t));
		
		$fatal("Terminating...");
		abort();
	}
	return;
}

#define stack_validator_check(stk, expr, comment) stack_validator_check_func((stk), (expr), #expr, comment);

void stack_validate(Stack* stk) {
	stack_validator_check(stk, stk != NULL, "Pointer is valid");
	stack_validator_check(stk, stk->data != NULL, "Stack data pointer is valid");
	stack_validator_check(stk, stk->real_data != NULL, "Stack data pointer is valid");
	stack_validator_check(stk, stk->real_data + 1 == stk->data, "Stack data pointer offset is correct");

	stack_validator_check(stk, stk->size <= stk->capacity, "Stack data size must be less than its capacity");
	stack_validator_check(stk, stk->six_seven == STACK_SIX_SEVEN, "SIX SEVEN676767676767676767");

	stack_validator_check(stk, stk->left_canary == STACK_STRUCT_LEFT_CANARY, NULL);
	stack_validator_check(stk, stk->right_canary == STACK_STRUCT_RIGHT_CANARY, NULL);

	Stack_element_t data_left_canary_value = *stack_get_data_left_canary(stk);
	Stack_element_t data_right_canary_value = *stack_get_data_right_canary(stk);
	
	stack_validator_check(stk, stack_canary_compare(data_left_canary_value, STACK_DATA_LEFT_CANARY), "Data left canary is not corrupted");
	stack_validator_check(stk, stack_canary_compare(data_right_canary_value, STACK_DATA_RIGHT_CANARY), "Data right canary is not corrupted");
	return;
}


int stack_new(Stack** stkp, size_t capacity) {
	assert(stkp != 0);
	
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
