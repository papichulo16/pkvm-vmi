#include "hvc.h"

long do_hvc(unsigned long num) {

  register unsigned long x0 __asm__("x0") = num;

  __asm__ __volatile__(
      "hvc #0\n\t"
      : "+r" (x0)
      :
      : "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9",
        "x10", "x11", "x12", "x13", "x14", "x15", "x16", "x17", "memory"
  );

  return x0;
}

