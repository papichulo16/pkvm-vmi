#include "bridge.h"
#include "gic.h"
#include "hvc.h"

#define BRIDGE_BASE 0x67000000UL

char g_bridge_buf[BRIDGE_BUF_SIZE];

static void bridge_copy(char* addr) {

  for (int i = 0; addr[i] && i < BRIDGE_BUF_SIZE; i++)
    g_bridge_buf[i] = addr[i];
}

static void bridge_buf_print() {

  int i;

  for (i = 0; i <= BRIDGE_BUF_SIZE && g_bridge_buf[i]; i++) 
    ((char *) BRIDGE_BASE)[i] = g_bridge_buf[i]; 

  // signals the device bridge the end of message
  ((char *) BRIDGE_BASE)[i] = '\0'; 
} 

void bridge_isr_handler(void* sp) {

  bridge_copy((char *) BRIDGE_BASE);
  
  if (do_pkvmi_hvc(0, 0) == 69)
    bridge_copy("it worked");
  else
    bridge_copy("no bueno");

  bridge_buf_print();

  gic_unmask_irq(BRIDGE_IRQ);
}
