/* SPDX-License-Identifier: MIT OR GPL-2.0-only */ /* Copyright (c) the Arbace authors */
/* Pages with other rules, the processor's registers, and small things machines have. Ours. */
#include "inner.h"
#include <linux/workqueue.h>
#include <linux/pci.h>
#include <linux/mm.h>
#include <linux/vmalloc.h>
#include <linux/msi.h>
#include <linux/eeprom_93cx6.h>
#include <linux/rtc.h>
#include <linux/pnp.h>
#include <linux/i8042.h>
#include <linux/serio.h>
#include <linux/input.h>
#include <linux/cper.h>
#include <linux/dmi.h>
#include <linux/efi.h>
#include <linux/regmap.h>
#include <linux/random.h>
#include <linux/sysrq.h>
#include <asm/set_memory.h>
#include <asm/msr.h>
#include <asm/smp.h>
#include <asm/fpu/api.h>
#include <asm/perf_event.h>
#include <asm/cpu.h>
#include <asm/cpu_device_id.h>
#include <asm/io.h>
#include <asm/pgtable.h>
MODULE_IMPORT_NS("EFIVAR");
static void pg_(const char *w, unsigned long a) { unsigned int l = 0; pte_t *p = lookup_address(a, &l); u64 v = p ? pte_val(*p) : 0; o("  %s: level %u, flags %llx\n", w, l, v & (_PAGE_RW | _PAGE_PWT | _PAGE_PCD | _PAGE_NX | _PAGE_PRESENT | (l == PG_LEVEL_4K ? _PAGE_PAT : 0))); }
T(walls) { struct page *p = alloc_pages(GFP_KERNEL, 3); if (!p) return; unsigned long a = (unsigned long)page_address(p); SAY(set_memory_uc(a, 8)); pg_("uncached", a); SAY(set_memory_wb(a, 8)); pg_("back", a); SAY(set_memory_wc(a, 2)); pg_("gathered", a); SAY(set_memory_wb(a, 2)); SAY(set_memory_encrypted(a, 1)); SAY(set_memory_decrypted(a, 1)); SAY(set_pages_uc(p, 4)); pg_("uncached", a + 8192); SAY(set_pages_wb(p, 4)); struct page *v[8]; for (int i = 0; i < 8; i++) v[i] = p + i; SAY(set_pages_array_uc(v, 8)); pg_("each", a + 7 * 4096); SAY(set_pages_array_wb(v, 8)); SAY(set_pages_array_wc(v, 5)); pg_("each", a + 4 * 4096); SAY(set_pages_array_wb(v, 5)); strcpy((char *)a, "still here"); o("  %s\n", (char *)a); __free_pages(p, 3);
  void __iomem *m = ioremap_uc(0xfed00000, 4096); SAY(m != NULL); if (m) { SAY(readl(m)); iounmap(m); } m = ioremap_wt(0xe0000000, 4096); SAY(m != NULL); if (m) iounmap(m); m = ioremap_prot(0xe0001000, 4096, PAGE_KERNEL_NOCACHE); SAY(m != NULL); if (m) iounmap(m); int h = arch_phys_wc_add(0xf0000000, 0x100000); SAY(h); SAY(arch_phys_wc_index(h)); arch_phys_wc_del(h); SAY(arch_io_reserve_memtype_wc(0xf0000000, 0x100000)); arch_io_free_memtype_wc(0xf0000000, 0x100000); SAY(pgprot_val(pgprot_writethrough(PAGE_KERNEL)) & (_PAGE_PWT | _PAGE_PCD));
  u64 q = 0; SAY(rdmsrq_on_cpu(0, 0x277, &q)); o("  %llx\n", q); SAY(wrmsrq_on_cpu(0, 0x277, q)); SAY(rdmsrq_safe_on_cpu(0, 0x277, &q)); struct msr __percpu *ms = msrs_alloc(); SAY(ms != NULL); if (ms) { rdmsr_on_cpus(cpumask_of(0), 0x277, ms); o("  %llx\n", per_cpu_ptr(ms, 0)->q); wrmsr_on_cpus(cpumask_of(0), 0x277, ms); msrs_free(ms); } u32 r[8] = { 0, 0x277 }; SAY(rdmsr_safe_regs_on_cpu(0, r)); o("  %x %x\n", r[0], r[2]); SAY(wrmsr_safe_regs_on_cpu(0, r)); wbinvd_on_all_cpus(); __delay(100); __ndelay(100); SAY(x86_family(0x000a06f2)); SAY(x86_model(0x000a06f2)); SAY(x86_stepping(0x000a06f2)); SAY(x86_family(0x00a20f12)); { static const struct x86_cpu_id none[] = { {} }; SAY(x86_match_min_microcode_rev(none)); } }
/* a 93C46 of ours: the answers to its three wires */
static u16 e_mem[64], e_word; static int e_bit, e_out; static bool e_we, e_was; static u32 e_in;
static void e_rd(struct eeprom_93cx6 *e) { e->reg_data_out = e_out; } static void e_wr(struct eeprom_93cx6 *e) { if (!e->reg_chip_select) { e_bit = 0; e_in = 0; } else if (e->reg_data_clock && !e_was && (e_bit || e->reg_data_in)) { e_in = e_in << 1 | !!e->reg_data_in; e_bit++; if (e_bit == 9) { u32 c = e_in & 0x1ff; if (c >> 6 == 6) e_word = e_mem[c & 63]; if (c >> 4 == 0x13) e_we = true; if (c >> 4 == 0x10) e_we = false; } else if (e_bit > 9) { e_out = e_word >> 15; e_word <<= 1; if (e_bit == 25 && (e_in >> 22 & 7) == 5 && e_we) e_mem[e_in >> 16 & 63] = e_in; } } e_was = e->reg_data_clock; }
static bool filt(u8 d, u8 s, struct serio *p, void *c) { return false; } static int vmf(struct notifier_block *n, unsigned long e, void *d) { o("    a new machine\n"); return 0; } static struct notifier_block vn = { .notifier_call = vmf }; static int c_probe(struct pnp_card_link *c, const struct pnp_card_device_id *i) { return 0; } static const struct pnp_card_device_id ci[] = { { .id = "OUR0001", .devs = { { "OUR0002" } } }, { .id = "" } }; static struct pnp_card_driver cd = { .name = "ourcard", .id_table = ci, .probe = c_probe };
static struct pci_dev *held; static int let_; static void let_go(struct work_struct *w) { let_ = 1; pci_cfg_access_unlock(held); } static DECLARE_DELAYED_WORK(lw, let_go);
T(smalls) { held = pci_get_device(PCI_ANY_ID, PCI_ANY_ID, NULL); if (held) { u16 v = 0; pci_cfg_access_lock(held); schedule_delayed_work(&lw, 3); int r = pci_user_read_config_word(held, 0, &v); o("a read waited for the lock: %d, %d %04x\n", let_, r, v); flush_delayed_work(&lw); pci_dev_put(held); let_ = 0; } struct eeprom_93cx6 e = { .register_read = e_rd, .register_write = e_wr, .width = PCI_EEPROM_WIDTH_93C46 }; for (int i = 0; i < 64; i++) e_mem[i] = i * 257 + 3; u16 w = 0; u8 b = 0; __le16 l[4]; u8 y[5]; eeprom_93cx6_read(&e, 5, &w); o("  word %x\n", w); eeprom_93cx6_multiread(&e, 6, l, 4); hx("  words", l, 8); eeprom_93cx6_readb(&e, 5, &b); o("  byte %x\n", b); eeprom_93cx6_multireadb(&e, 6, y, 5); hx("  bytes", y, 5); eeprom_93cx6_wren(&e, true); SAY(e_we); eeprom_93cx6_write(&e, 5, 0xbeef); o("  now %x\n", e_mem[5]); eeprom_93cx6_wren(&e, false); SAY(e_we);
  SAY(rtc_month_days(1, 2028)); SAY(rtc_month_days(1, 2027)); SAY(rtc_year_days(1, 2, 2028)); struct rtc_device *r = rtc_class_open("rtc0"); SAY(r != NULL); if (r) { struct rtc_wkalrm a = { 0 }; SAY(rtc_read_alarm(r, &a)); o("  set %d\n", a.enabled); rtc_class_close(r); } SAY(rtc_class_open("rtc9") == NULL);
  SAY(pnp_register_card_driver(&cd)); pnp_unregister_card_driver(&cd); SAY(pnp_range_reserved(0xfed00000, 0xfed003ff)); SAY(i8042_install_filter(filt, NULL)); SAY(i8042_install_filter(filt, NULL)); i8042_lock_chip(); i8042_unlock_chip(); SAY(i8042_remove_filter(filt)); SAY(i8042_remove_filter(filt)); SAY(register_random_vmfork_notifier(&vn)); SAY(unregister_random_vmfork_notifier(&vn)); SAY(rng_is_initialized());
  int m = input_get_new_minor(200, 4, true), n = input_get_new_minor(200, 4, false); SAY(m); SAY(n); input_free_minor(m); input_free_minor(n); struct input_dev *i = devm_input_allocate_device(here), *j = devm_input_allocate_device(here); SAY(i && j); if (i && j) { i->name = "ours"; input_set_abs_params(i, ABS_X, 1, 99, 2, 3); input_copy_abs(j, ABS_Y, i, ABS_X); o("  %d %d %d %d\n", input_abs_get_min(j, ABS_Y), input_abs_get_max(j, ABS_Y), input_abs_get_fuzz(j, ABS_Y), input_abs_get_flat(j, ABS_Y)); j->name = "theirs"; SAY(input_register_device(j)); SAY(input_device_enabled(j)); input_unregister_device(j); input_free_device(i); }
  for (int s = 0; s < 6; s++) o("  %s,", cper_severity_str(s)); for (int s = 0; s < 18; s++) o(" %s,", cper_mem_err_type_str(s)); o("\n"); for (int s = 0; s < 28; s += 3) o("  %s,", cper_mem_err_status_str((u64)s << 8)); o("\n"); { u64 x = cper_next_record_id(), z = cper_next_record_id(); SAY(z - x); static const char *const st[] = { "one", "two", "three" }; char t[64]; SAY(cper_bits_to_str(t, 64, 5, st, 3)); o("  %s\n", t); struct cper_sec_mem_err me = { .validation_bits = 0x3fffff, .node = 1, .card = 2, .module = 3, .bank = 4, .device = 5, .row = 6, .column = 7, .bit_pos = 8, .rank = 9, .mem_array_handle = 0x1000, .mem_dev_handle = 0x1100, .extended = 2, .requestor_id = 11, .responder_id = 12, .target_id = 13 }; struct cper_mem_err_compact mc; cper_mem_err_pack(&me, &mc); char *u = kzalloc(1024, GFP_KERNEL); SAY(cper_mem_err_location(&mc, u)); o("  %s\n", u); memset(u, 0, 64); SAY(cper_dimm_err_location(&mc, u)); o("  %s\n", u); kfree(u); }
  { u16 h = dmi_memdev_handle(0); SAY(h); const char *bk = NULL, *dv = NULL; dmi_memdev_name(h, &bk, &dv); o("  %s %s %lld %d\n", bk ?: "-", dv ?: "-", (s64)dmi_memdev_size(h) >> 20, dmi_memdev_type(h)); } SAY(efivar_is_available()); SAY(efivar_supports_writes()); static const efi_status_t es[] = { EFI_SUCCESS, EFI_NOT_FOUND, EFI_WRITE_PROTECTED, EFI_ABORTED }; for (int s = 0; s < 4; s++) SAY(efi_status_to_err(es[s])); struct reg_default f[4] = { { 9, 1 }, { 3, 2 }, { 7, 3 }, { 1, 4 } }; regcache_sort_defaults(f, 4); o("  %u %u %u %u\n", f[0].reg, f[1].reg, f[2].reg, f[3].reg); static const struct regmap_range rg[] = { { 1, 5 }, { 9, 12 } }; SAY(regmap_reg_in_ranges(10, rg, 2)); SAY(regmap_reg_in_ranges(6, rg, 2)); SAY(sysrq_mask() != 0); }
