#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "cli.h"
#include "pkvmi.h"
#include "pkvmi_args.h"
#include "print.h"

#define LINE_LEN 256

static long g_fd;

static const unsigned long g_ioctls[] = {
	[PKVMI_REG_DUMP] = HYPM_REG_DUMP,
	[PKVMI_READ_PA] = HYPM_READ_PA,
	[PKVMI_REG_DUMP_EL1] = HYPM_REG_DUMP_EL1,
	[PKVMI_READ_PA_EL1] = HYPM_READ_PA_EL1,
	[PKVMI_READ_VA] = HYPM_READ_VA,
	[PKVMI_READ_VA_EL1] = HYPM_READ_VA_EL1,
};

static void print_byte_hex(unsigned char b) {

	char buf[2];
	int hi = b >> 4;
	int lo = b & 0xf;

	buf[0] = hi < 10 ? '0' + hi : 'a' + hi - 10;
	buf[1] = lo < 10 ? '0' + lo : 'a' + lo - 10;

	write(1, buf, sizeof(buf));
}

static long read_line(char *buf, long max) {

	long len = 0;

	while (len < max - 1) {
		char c;
		long r = read(0, &c, 1);

		if (r <= 0)
			return len == 0 ? -1 : len;

		if (c == '\n')
			break;

		buf[len++] = c;
	}

	buf[len] = 0;

	return len;
}

long cli_exec_cmd(int cmd, void *page) {

	return ioctl((int)g_fd, g_ioctls[cmd], (unsigned long)page) ? -errno : 0;
}

int main(void) {

	char line[LINE_LEN];
	char msg[IOCTL_MSG_LEN];

	g_fd = open("/dev/pkvmi", O_RDWR | O_CLOEXEC);

	if (g_fd < 0) {
		print("cannot open /dev/pkvmi\n");
		exit(1);
	}

	if (ioctl((int)g_fd, HYPM_INIT, (unsigned long)msg) != 0)
		print("init failed\n");
	else
		print("pkvmi init: ");

	print(msg);
	print("\n");

	for (;;) {
		long len;

		cli_print_tag();

		len = read_line(line, LINE_LEN);

		if (len < 0)
			break;

		if (cli_run_line(line))
			break;
	}

	print("bye\n");
	exit(0);
}

