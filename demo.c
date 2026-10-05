#include <stdio.h>

#define SPDEBUG_IMPLEMENTATION
#include "../spdebug2/spdebug.h"

#define Stack_element_t int
#define SP_STACK_IMPLEMENTATION
#define SP_STACK_ALWAYS_VALIDATE
#include "stack.h"

int main() {
	debug_config.log_file_path = "stack.log";
	
	$initp("Stack demo");
	
	Stack* stk;
	int error = 0;
	
	error = stack_new(&stk, 10);
	assert(!error);

	$info("Pushing elements on a stack");
	for (int i = 0; i < 10; i++) {
		int elem = 256*i;

		error = stack_push(stk, elem);
		assert(!error);

		$info("Put element %d", elem);
	}

	print_stack_info(stk);

	$info("Popping elements from a stack");
	while (!stack_empty(stk)) {
		int elem;
		error = stack_pop(stk, &elem);

		assert(!error);

		$info("Got element %d", elem);
	}

	$info("Corrupting stack structure to test the validator");

	stk->data -= 67;

	stack_free(&stk);
}
