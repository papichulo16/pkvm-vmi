#include <asm/kvm_pkvm_module.h>
#include <nvhe/trap_handler.h>

#include "el2.h"

#define SCAN_SIZE SZ_16M
#define SYMS_MIN  1000
#define SYMS_MAX  1000000
#define NR_TOKENS 256

static phys_addr_t g_offsets_pa;
static phys_addr_t g_names_pa;
static unsigned long g_base;
static unsigned int g_num;

static char g_tokens[PAGE_SIZE];
static u16 g_token_index[NR_TOKENS];

static u8 g_page[PAGE_SIZE] __aligned(PAGE_SIZE);
static phys_addr_t g_page_pa;

static void* sym_read_ptr(phys_addr_t pa) {

  if ((pa & PAGE_MASK) != g_page_pa) {
    g_page_pa = pa & PAGE_MASK;
    host_el1_read_pa(g_page, (void *) g_page_pa);
  }

  return g_page + (pa & ~PAGE_MASK);
}

static phys_addr_t sym_read_len(phys_addr_t pa, unsigned int* len) {

  *len = *(u8 *) sym_read_ptr(pa++);

  if (*len & 0x80)
    *len = (*len & 0x7f) | (*(u8 *) sym_read_ptr(pa++) << 7);

  return pa;
}

static bool sym_load_tokens(phys_addr_t pa) {

  unsigned int off = 0;

  for (int i = 0; i < NR_TOKENS; i++) {

    g_token_index[i] = off;

    while (off < PAGE_SIZE - 1 && (g_tokens[off] = *(char *) sym_read_ptr(pa + off)))
      off++;

    g_tokens[off] = '\0';
    off = min_t(unsigned int, off + 1, PAGE_SIZE - 1);
  }

  return g_tokens[g_token_index['0']] == '0';
}

static bool sym_load_kallsyms(phys_addr_t pa, phys_addr_t end_pa) {

  bool found = false;
  unsigned long base = *(unsigned long *) sym_read_ptr(pa);
  phys_addr_t offsets_pa;
  phys_addr_t tail = pa + 16;
  unsigned int num;
  unsigned int len;

  if (base < PAGE_OFFSET || !IS_ALIGNED(base, SZ_64K))
    goto end;

  num = *(unsigned int *) sym_read_ptr(pa + 8);
  offsets_pa = pa - ALIGN(num * 4UL, 8);

  if (num < SYMS_MIN || num > SYMS_MAX || *(unsigned int *) sym_read_ptr(offsets_pa))
    goto end;

  for (unsigned int i = 0; i < num && tail < end_pa; i++)
    tail = sym_read_len(tail, &len) + len;

  tail = ALIGN(tail, 8) + DIV_ROUND_UP(num, 256) * 4UL;
  tail = ALIGN(tail, 8) + num * 3UL;

  if (tail >= end_pa || !sym_load_tokens(ALIGN(tail, 8)))
    goto end;

  g_offsets_pa = offsets_pa;
  g_names_pa = pa + 16;
  g_base = base;
  g_num = num;
  found = true;

end:
  return found;
}

static bool sym_match_name(phys_addr_t pa, unsigned int len, const char* name) {

  bool match = false;
  const char* token = &g_tokens[g_token_index[*(u8 *) sym_read_ptr(pa)]] + 1;

  while (1) {

    for (; *token; token++, name++)
      if (*token != *name)
        goto end;

    if (!--len)
      break;

    token = &g_tokens[g_token_index[*(u8 *) sym_read_ptr(++pa)]];
  }

  match = !*name;

end:
  return match;
}

int sym_find_kallsyms(void) {

  phys_addr_t end_pa = read_sysreg(ttbr1_el1) & GENMASK_ULL(47, 12);
  int ret = -ENOENT;

  for (phys_addr_t pa = end_pa - 8; ret && pa > end_pa - SCAN_SIZE; pa -= 8)
    if (sym_load_kallsyms(pa, end_pa))
      ret = 0;

  return ret;
}

unsigned long sym_find_kallsyms_symbol(const char* name) {

  unsigned long ret = 0;
  phys_addr_t pa = g_names_pa;
  unsigned int len;

  for (unsigned int i = 0; i < g_num; i++, pa += len) {

    pa = sym_read_len(pa, &len);

    if (sym_match_name(pa, len, name)) {
      ret = g_base + *(unsigned int *) sym_read_ptr(g_offsets_pa + i * 4UL);
      break;
    }
  }

  return ret;
}
