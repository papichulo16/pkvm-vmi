#ifndef INSP_BRIDGE_H
#define INSP_BRIDGE_H

void bridge_init(void);
void bridge_load_msg(char* msg);
void bridge_wait_msg(void);

unsigned long bridge_device_read(unsigned long off);
void bridge_device_write(unsigned long off, unsigned long val);

#endif
