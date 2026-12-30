__asm__(".include \"pvm_asm.inc\"\n");

#include <stddef.h>
#include "gic.h"
#include "bridge.h"
#include "cli.h"
#include "hvc.h"
#include "print.h"

#define BRIDGE_BASE 0x67000000UL
#define ISR_TABLE_MAX 8

static void (* isr_table[])(void *) = {
  [0 ... ISR_TABLE_MAX] = NULL,
  [BRIDGE_IRQ] = bridge_isr_handler,
};

static void arm64_disable_dcache(void) {
    unsigned long sctlr;

    __asm__ __volatile__(
        "mrs %[sctlr], sctlr_el1\n\t"
        "bic %[sctlr], %[sctlr], #(1 << 2)\n\t"
        "msr sctlr_el1, %[sctlr]\n\t"
        "dsb sy\n\t"
        "isb\n\t"
        : [sctlr] "=r" (sctlr)
        :
        : "memory"
    );
}

void sync_handler(void* sp) {}
void fiq_handler(void* sp) {}
void serror_handler(void* sp) {}

void irq_handler(void* sp) {

  unsigned int irq = gic_read_irq();
  unsigned int isr_idx = irq - 0x20;

  if (isr_idx > ISR_TABLE_MAX)
    goto end;

  if (!isr_table[isr_idx])
    goto end;

  (isr_table[isr_idx])(sp);

end:
  gic_eoi(irq);
}

// https://wiki.osdev.org/AArch64_Exceptions
static void init_vbar_el1() {

  __asm__(
      "adr x0, vbase\n\t"
      "msr vbar_el1, x0\n\t"
      ::: "x0"
  );
}

static void init_boot() {

  init_vbar_el1();
  init_gic();

  // unmask interrupts on the CPU CPSR as well
  __asm__ __volatile__("msr daifclr, #2" ::: "memory");
} 

static void __attribute__((noreturn)) idle() {
  while (1) {
    __asm__("wfi");
  }
}

void __attribute__((noreturn, used)) boot_start() {

  long ret;

  arm64_disable_dcache();

  ret = pkvmi_page_init();

  if (ret)
    print_err("pkvmi init", ret);

  cli_print_tag();
  init_boot();

  //*((volatile unsigned int *) BRIDGE_BASE) = 0x41;

  idle();
}

