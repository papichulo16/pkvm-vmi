#include "gic.h"

#define GICD_BASE        0x08000000UL
#define GICR_BASE        0x080A0000UL

#define GICD_CTLR        0x0000
#define GICD_IGROUPR     0x0080
#define GICD_ISENABLER   0x0100
#define GICD_ICENABLER   0x0180
#define GICD_IPRIORITYR  0x0400
#define GICD_ICFGR       0x0c00
#define GICD_IROUTER     0x6000

#define GICD_CTLR_RWP    (1U << 31)
#define GICD_CTLR_ARE    (1U << 4)
#define GICD_CTLR_GRP1   (1U << 1)
#define GICD_ICFGR_EDGE  (2U)

#define GICR_WAKER       0x0014
#define GICR_WAKER_SLEEP (1U << 1)
#define GICR_WAKER_ASLP  (1U << 2)

#define GICR_SGI_FRAME   0x10000
#define GIC_INTID_MASK   0xffffff

#define GIC_INTID        32
#define GIC_PRIO         0xa0

static volatile unsigned int* gic_reg32(unsigned long base, unsigned long off) {

  return (volatile unsigned int *) (base + off);
}

static void gic_init_dist(void) {

  *gic_reg32(GICD_BASE, GICD_CTLR) = GICD_CTLR_ARE | GICD_CTLR_GRP1;

  while (*gic_reg32(GICD_BASE, GICD_CTLR) & GICD_CTLR_RWP)
    ;
}

static void gic_init_redist(void) {

  volatile unsigned int* waker = gic_reg32(GICR_BASE, GICR_WAKER);

  *waker &= ~GICR_WAKER_SLEEP;

  while (*waker & GICR_WAKER_ASLP)
    ;
}

static void gic_init_cpu(void) {

  __asm__ __volatile__(
      "mrs x0, icc_sre_el1\n\t"
      "orr x0, x0, #1\n\t"
      "msr icc_sre_el1, x0\n\t"
      "isb\n\t"
      "mov x0, #0xff\n\t"
      "msr icc_pmr_el1, x0\n\t"
      "mov x0, #1\n\t"
      "msr icc_igrpen1_el1, x0\n\t"
      "isb\n\t"
      ::: "x0", "memory"
  );
}

static void gic_enable_spi(unsigned int intid) {

  unsigned int bit = 1U << (intid % 32);

  *gic_reg32(GICD_BASE, GICD_IGROUPR + (intid / 32) * 4) |= bit;
  *((volatile unsigned char *) (GICD_BASE + GICD_IPRIORITYR + intid)) = GIC_PRIO;
  *((volatile unsigned long *) (GICD_BASE + GICD_IROUTER + intid * 8)) = 0;
  *gic_reg32(GICD_BASE, GICD_ICFGR + (intid / 16) * 4) |= GICD_ICFGR_EDGE << ((intid % 16) * 2);
  *gic_reg32(GICD_BASE, GICD_ISENABLER + (intid / 32) * 4) = bit;
}

void init_gic(void) {

  gic_init_dist();
  gic_init_redist();
  gic_init_cpu();
  gic_enable_spi(GIC_INTID);
}

static volatile unsigned int* gic_enable_reg(unsigned int num, unsigned long off) {

  /* SGIs and PPIs (0-31) are per-CPU, so they live in the redistributor */
  unsigned long base = num < 32 ? GICR_BASE + GICR_SGI_FRAME : GICD_BASE;

  return gic_reg32(base, off + (num / 32) * 4);
}

unsigned int gic_read_irq(void) {

  unsigned long iar;

  __asm__ __volatile__("mrs %0, icc_iar1_el1" : "=r" (iar) :: "memory");

  return iar & GIC_INTID_MASK;
}

void gic_mask_irq(unsigned int num) {

  *gic_enable_reg(num, GICD_ICENABLER) = 1U << (num % 32);
}

void gic_unmask_irq(unsigned int num) {

  *gic_enable_reg(num, GICD_ISENABLER) = 1U << (num % 32);
}

void gic_eoi(unsigned int num) {

  unsigned long intid = num;

  __asm__ __volatile__(
      "msr icc_eoir1_el1, %0\n\t"
      "isb\n\t"
      :: "r" (intid) : "memory"
  );
}
