#include <stdio.h>

#define SPDEBUG_IMPLEMENTATION
#include "../spdebug2/spdebug.h"

#define Stack_element_t int
#define SP_STACK_IMPLEMENTATION
#include "stack.h"

int main() {
	$initp("Stack demo");
	
	Stack* stk;
	int error = 0;
	
	error = stack_new(&stk, 10);
	assert(!error);

	$info("Pushing elements on a stack");
	for (int i = 0; i < 10; i++) {
		int elem = 100*i;

		error = stack_push(stk, elem);
		assert(!error);

		$info("Put element %d", elem);
	}

	$info("Popping elements from a stack");
	while (!stack_empty(stk)) {
		int elem;
		error = stack_pop(stk, &elem);

		assert(!error);

		$info("Got element %d", elem);
	}

	stack_free(&stk);
}
