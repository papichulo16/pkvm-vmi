#include "bridge.h"
#include "gic.h"

#define BRIDGE_BASE 0x67000000UL

void bridge_isr_handler(void* sp) {

  *((volatile unsigned int *) BRIDGE_BASE) = 67;

  gic_unmask_irq(BRIDGE_IRQ);
}

