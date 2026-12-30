
extern struct pkvm_module_ops* ops;
extern void* shared_page;
extern void* kimage_voff;

void pkvmi_pvm_hvc(struct kvm_cpu_context *ctx);

void host_el2_reg_dump(void* dst_page);
int host_el2_read_va(void* dst_page, unsigned long va);
int host_el2_read_pa(void* dst_page, void* pa);

bool el2_va_mapped(unsigned long va);

void host_el1_reg_dump(void* dst_page);
int host_el1_read_va(void* dst_page, unsigned long va);
int host_el1_read_pa(void* dst_page, void* pa);
void* host_el1_map_va(unsigned long va);
void host_el1_unmap(void);

int sym_find_kallsyms(void);
unsigned long sym_find_kallsyms_symbol(const char* name);

