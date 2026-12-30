#include "print.h"

void print_hex(unsigned long v) {

	char buf[19];
	int i;

	buf[0] = '0';
	buf[1] = 'x';

	for (i = 0; i < 16; i++) {
		int nib = (v >> ((15 - i) * 4)) & 0xf;

		buf[2 + i] = nib < 10 ? '0' + nib : 'a' + nib - 10;
	}

	buf[18] = 0;

	print(buf);
}

void print_err(const char *what, long err) {

	print(what);
	print(" failed, errno ");
	print_hex(-err);
	print("\n");
}
