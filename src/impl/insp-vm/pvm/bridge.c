#include <linux/errno.h>

#include "bridge.h"
#include "cli.h"
#include "gic.h"
#include "hvc.h"
#include "print.h"

#define BRIDGE_BASE 0x67000000UL

char g_bridge_buf[BRIDGE_BUF_SIZE];

static void bridge_read_line(void) {

  volatile char* bridge = (volatile char *) BRIDGE_BASE;
  int i = 0;

  do {
    g_bridge_buf[i] = bridge[i];
  } while (g_bridge_buf[i] && ++i < BRIDGE_BUF_SIZE);

  g_bridge_buf[BRIDGE_BUF_SIZE - 1] = '\0';
}

static void bridge_print(const char* str) {

  volatile char* bridge = (volatile char *) BRIDGE_BASE;
  int i;

  for (i = 0; str[i]; i++)
    bridge[i] = str[i];

  bridge[i] = '\0';
}

void print(const char* str) {

  bridge_print(str);
}

long cli_exec_cmd(int cmd, void* page) {

  long ret = do_pkvmi_hvc(cmd, *(unsigned long *) page);

  if (ret > 0)
    ret = -EIO;

  if (!ret)
    pkvmi_page_copy(page);

  return ret;
}

void bridge_isr_handler(void* sp) {

  bridge_read_line();
  cli_run_line(g_bridge_buf);
  cli_print_tag();

  gic_unmask_irq(BRIDGE_IRQ);
}
