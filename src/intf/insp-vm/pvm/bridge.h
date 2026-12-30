#ifndef PVM_BRIDGE_H
#define PVM_BRIDGE_H

#define BRIDGE_IRQ 0
#define BRIDGE_BUF_SIZE 0x100

extern char g_bridge_buf[BRIDGE_BUF_SIZE];

void bridge_isr_handler(void* sp);

#endif
