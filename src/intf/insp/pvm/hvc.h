#ifndef HVC_H
#define HVC_H

long do_hvc(unsigned long num, unsigned long arg1, unsigned long arg2);
long do_pkvmi_hvc(unsigned long cmd, unsigned long arg);

long pkvmi_page_init(void);
void pkvmi_page_copy(void* dst);

#endif
