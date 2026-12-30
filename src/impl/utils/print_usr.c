#include <unistd.h>

#include "print.h"

static unsigned long str_len(const char *s) {

	unsigned long len = 0;

	while (s[len])
		len++;

	return len;
}

void print(const char *str) {

	write(1, str, str_len(str));
}
