#ifndef GIC_H
#define GIC_H

void init_gic(void);

unsigned int gic_read_irq(void);

void gic_mask_irq(unsigned int num);
void gic_unmask_irq(unsigned int num);
void gic_eoi(unsigned int num);

#endif

