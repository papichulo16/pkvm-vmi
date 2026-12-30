#include <asm/kvm_pkvm_module.h>
#include <nvhe/trap_handler.h>

#include "el2.h"
#include "pkvmi_args.h"
#include "pkvmi_err.h"

#define PVM_HVC_ID 67
#define EC_HVC64 0x16

struct pkvm_module_ops* ops;

static void** p_vm_table;
static void* vm_table;
static void** pvm_exit_handlers;
static bool (*g_orig_pvm_hvc)(struct kvm_vcpu*, u64*);
void* kimage_voff;

void* shared_page;
static u64 shared_pfn;

static u8 g_sym_page[PAGE_SIZE];

static unsigned long find_vm_table_hva(void) {

  unsigned long ret = PKVMI_ERR(PKVMI_ERR_VM_TABLE_HVA, -EFAULT);

  if (!p_vm_table)
    goto end;

  vm_table = *p_vm_table;
  ret = PKVMI_ERR(PKVMI_ERR_VM_TABLE_PTR, -EFAULT);

  // page aligned
  if (!vm_table || (unsigned long) vm_table & 0xfff)
    goto end;

  ret = PKVMI_OK;

end:
  return ret;
}

static unsigned long share_page(u64 pfn) {

  unsigned long ret = PKVMI_ERR(PKVMI_ERR_SHARE_BUSY, -EBUSY);
  void * page;
  int err;

  if (shared_page)
    goto end;

  err = ops->host_share_hyp(pfn);
  ret = PKVMI_ERR(PKVMI_ERR_HOST_SHARE, err);

  if (err)
    goto end;

  page = ops->hyp_va((phys_addr_t) pfn << PAGE_SHIFT);
	err = ops->pin_shared_mem(page, page + PAGE_SIZE);
  ret = PKVMI_ERR(PKVMI_ERR_PIN_SHARED, err);

  if (err) {
		ops->host_unshare_hyp(pfn);
		goto end;
	}

  shared_page = page;
	shared_pfn = pfn;
  ret = PKVMI_OK;

end:
  return ret;
}

static unsigned long pkvmi_init_globals(u64 pfn) {

  unsigned long ret = find_vm_table_hva();

  if (ret)
    goto end;

  ret = share_page(pfn);

end:
  return ret;
}

static int find_sym_va(const char* name, unsigned long* va) {

  *va = sym_find_kallsyms_symbol(name);

  return *va ? 0 : -ENOENT;
}

static int read_kimage_voff(void) {

  unsigned long va;
  int ret = find_sym_va("kimage_voffset", &va);

  if (ret)
    goto end;

  ret = host_el1_read_va(g_sym_page, va);

  if (ret)
    goto end;

  kimage_voff = *(void **) (g_sym_page + (va & ~PAGE_MASK));

end:
  return ret;
}

static int find_sym_hva(const char* name, void*** hva) {

  unsigned long va;
  int ret = find_sym_va(name, &va);

  if (ret)
    goto end;

  *hva = ops->hyp_va(va - (unsigned long) kimage_voff);

end:
  return ret;
}

static int init_sym_search(void) {

  int ret = sym_find_kallsyms();

  if (ret)
    goto end;

  ret = read_kimage_voff();

  if (ret)
    goto end;

  ret = find_sym_hva("__kvm_nvhe_vm_table", &p_vm_table);

  if (ret)
    goto end;

  ret = find_sym_hva("__kvm_nvhe_pvm_exit_handlers", &pvm_exit_handlers);

end:
  return ret;
}

static bool pvm_hvc_hook(struct kvm_vcpu* vcpu, u64* exit_code) {

  bool ret = true;

  if (cpu_reg(&vcpu->arch.ctxt, 0) != PVM_HVC_ID)
    ret = g_orig_pvm_hvc(vcpu, exit_code);
  else
    pkvmi_pvm_hvc(&vcpu->arch.ctxt);

  return ret;
}

static void hook_pvm_hvc(void) {

  void** handler = ops->fixmap_map(ops->hyp_pa(&pvm_exit_handlers[EC_HVC64]));

  g_orig_pvm_hvc = *handler;
  *handler = pvm_hvc_hook;

  ops->fixmap_unmap();
}

void pkvmi_hvc(struct kvm_cpu_context *ctx) {}

void pkvmi_pvm_hvc(struct kvm_cpu_context *ctx) {

  switch (cpu_reg(ctx, 1)) {

    case PKVMI_INIT:

      cpu_reg(ctx, 1) = pkvmi_init_globals(cpu_reg(ctx, 2));
      break;

    case PKVMI_REG_DUMP:

      if (!shared_page) {
        cpu_reg(ctx, 1) = 1;
        break;
      }

      host_el2_reg_dump(shared_page);
      cpu_reg(ctx, 1) = 0;
      break;

    case PKVMI_READ_PA:

      if (!shared_page) {
        cpu_reg(ctx, 1) = 1;
        break;
      }

      cpu_reg(ctx, 1) = host_el2_read_pa(shared_page, (void *) cpu_reg(ctx, 2));
      break;

    case PKVMI_REG_DUMP_EL1:

      if (!shared_page) {
        cpu_reg(ctx, 1) = 1;
        break;
      }

      host_el1_reg_dump(shared_page);
      cpu_reg(ctx, 1) = 0;
      break;

    case PKVMI_READ_PA_EL1:

      if (!shared_page) {
        cpu_reg(ctx, 1) = 1;
        break;
      }

      cpu_reg(ctx, 1) = host_el1_read_pa(shared_page, (void *) cpu_reg(ctx, 2));
      break;

    case PKVMI_READ_VA:

      if (!shared_page) {
        cpu_reg(ctx, 1) = 1;
        break;
      }

      cpu_reg(ctx, 1) = host_el2_read_va(shared_page, cpu_reg(ctx, 2));
      break;

    case PKVMI_READ_VA_EL1:

      if (!shared_page) {
        cpu_reg(ctx, 1) = 1;
        break;
      }

      cpu_reg(ctx, 1) = host_el1_read_va(shared_page, cpu_reg(ctx, 2));
      break;

    default:

      cpu_reg(ctx, 1) = 1;
      break;
  }

  cpu_reg(ctx, 0) = 69;
}

int pkvmi_init(struct pkvm_module_ops* _ops) {

  int ret;

  ops = _ops;
  ret = init_sym_search();

  if (ret)
    goto end;

  hook_pvm_hvc();

end:
  return ret;
}

