#include <stdio.h>
#include <stdint.h>

uint64_t g(uint32_t n) {
	if(n <= 1) {
		return n;
	}
	else {
		return g(n - 1) + g(n - 2);
	}
}

uint64_t f(uint32_t n) {
	uint64_t a = g(38);
	printf("g(38) = %llu\n", a);
	if(n == 0 && a != n) {
		return 1;
	}
	else {
		return n * f(n - 1);
	}
}

int main() {
	uint64_t r = f(5);
	printf("f(5) = %llu\n", r);
	return 0;
}
