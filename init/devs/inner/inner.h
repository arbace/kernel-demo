/* SPDX-License-Identifier: MIT OR GPL-2.0-only */ /* Copyright (c) the Arbace authors */
/* What the parts of the demo's module for devices share. A test's report is told with o(); a test that leaves something behind for the program outside ends with its name and _gone. Ours. */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/delay.h>
#include <linux/err.h>
void o(const char *f, ...) __printf(1, 2);
void hx(const char *w, const void *p, size_t n);
u32 sum(const void *p, size_t n);
extern struct device *here;
#define TESTS(X) X(regs) X(regs_gone) X(rawregs) X(battery) X(battery_gone) X(warmth) X(warmer) X(warmth_gone) X(speeds) X(speeds_gone) X(dog) X(dog_gone) X(cells) X(cells_gone) X(ptp) X(ptp_event) X(ptp_gone) X(mail) X(parts) X(engine) X(engine_gone) X(props) X(links) X(res) X(classes) X(helpers) X(power) X(sums) X(ciphers) X(slows) X(pressing) X(secrets) X(fixes) X(ports) X(lines) X(topo) X(topo_gone) X(uart) X(uart_mid) X(uart_gone) X(tty) X(tty_mid) X(tty_drop) X(tty_sak) X(tty_gone) X(oldkeys) X(oldkeys_mid) X(oldkeys_gone) X(inputs) X(press) X(hold) X(shifts) X(inputs_gone) X(scsi) X(scsi_mid) X(scsi_gone) X(ata) X(ata_mid) X(ata_gone) X(plates) X(plates_mid) X(plates_gone) X(guard) X(guard_dma) X(guard_bind) X(guard_put) X(guard_fault) X(guard_reach) X(guard_let) X(guard_gone) X(firm) X(firm_ask) X(firm_dep) X(firm_power) X(firm_gpe) X(firm_res) X(firm_props) X(firm_ec) X(firm_cppc) X(firm_perf) X(firm_idle) X(firm_prof) X(firm_prof_gone) X(firm_tables) X(firm_note) X(firm_gone) X(frames) X(fences) X(shared) X(rings) X(sleepy) X(walls) X(smalls) X(shapes) X(shapes_gone) X(nights) X(nights_told) X(nights_refuse) X(nights_stir) X(nights_line) X(nights_gone) X(ported) X(ported_told) X(ported_gone) X(flatport) X(flatport_gone) X(syskeys)
#define T(n) void t_##n(void); void t_##n(void)
#define SAY(e) o("%s: %ld\n", #e, (long)(e))
#define ERR(p) ({ const void *p_ = (p); IS_ERR(p_) ? PTR_ERR(p_) : p_ ? 0L : 1L; })
