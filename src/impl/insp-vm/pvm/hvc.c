#include "hvc.h"
#include "pkvmi_args.h"

#define PKVMI_HVC_ID 67
#define PAGE_SIZE 0x1000

static unsigned long g_shared_page[PAGE_SIZE / sizeof(unsigned long)] __attribute__((aligned(PAGE_SIZE)));

long do_hvc(unsigned long num, unsigned long arg1, unsigned long arg2) {

  register unsigned long x0 __asm__("x0") = num;
  register unsigned long x1 __asm__("x1") = arg1;
  register unsigned long x2 __asm__("x2") = arg2;

  __asm__ __volatile__(
      "hvc #0\n\t"
      : "+r" (x0), "+r" (x1), "+r" (x2)
      :
      : "x3", "x4", "x5", "x6", "x7", "x8", "x9",
        "x10", "x11", "x12", "x13", "x14", "x15", "x16", "x17", "memory"
  );

  return x0;
}

long do_pkvmi_hvc(unsigned long cmd, unsigned long arg) {

  return do_hvc(PKVMI_HVC_ID, cmd, arg);
}

long pkvmi_page_init(void) {

  *(volatile unsigned long *) g_shared_page = 0;

  return do_pkvmi_hvc(PKVMI_INIT, (unsigned long) g_shared_page);
}

void pkvmi_page_copy(void* dst) {

  for (unsigned long i = 0; i < PAGE_SIZE / sizeof(unsigned long); i++)
    ((unsigned long *) dst)[i] = g_shared_page[i];
}
