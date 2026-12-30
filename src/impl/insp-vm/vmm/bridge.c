#include <stdlib.h>
#include <string.h>
#include <semaphore.h>

#include "bridge.h"
#include "print.h"

#define BRIDGE_OUT_SIZE 0x1000

static char* g_bridge_msg;
static sem_t g_bridge_done;

static char g_bridge_out[BRIDGE_OUT_SIZE + 1];

void bridge_init(void) {

  sem_init(&g_bridge_done, 0, 0);
}

void bridge_load_msg(char* msg) {

  char* n = strchr(msg, '\n');

  if(n)
    *n = '\0';

  g_bridge_msg = msg;
}

void bridge_wait_msg(void) {

  sem_wait(&g_bridge_done);
}

unsigned long bridge_device_read(unsigned long off) {

  char c = 0;

  if (!g_bridge_msg)
    goto out;

  c = g_bridge_msg[off];

  if (c)
    goto out;

  free(g_bridge_msg);
  g_bridge_msg = NULL;
  
  sem_post(&g_bridge_done);

out:
  return (unsigned char) c;
}

void bridge_device_write(unsigned long off, unsigned long val) {

  char c = (char) val;

  if (off >= BRIDGE_OUT_SIZE)
    goto out;

  g_bridge_out[off] = c;

  if (!c) {

    print(g_bridge_out);
    print("\n");
  }

out:
  return;
}
