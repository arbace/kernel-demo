/* SPDX-License-Identifier: MIT OR GPL-2.0-only */ /* Copyright (c) the Arbace authors */
/* What a machine that goes to sleep asks of its devices: a small family of devices that write down each call, one that may stay asleep, some asked side by side, a domain, a source that wakes, and one that refuses at a stage of choice. Ours. */
#include "inner.h"
#include <linux/pm.h>
#include <linux/pm_runtime.h>
#include <linux/pm_wakeup.h>
#include <linux/pm_qos.h>
#include <linux/pm_domain.h>
#include <linux/suspend.h>
#include <linux/syscore_ops.h>
#include <linux/spinlock.h>
#include <linux/interrupt.h>
static char book[6000]; static int at_; static DEFINE_SPINLOCK(bl); static atomic_t aside; static int refuse, stage_; static struct platform_device *d[6]; static struct wakeup_source *ws;
static void w(const char *n, const char *c) { unsigned long f; spin_lock_irqsave(&bl, f); if (at_ < sizeof book - 60) at_ += scnprintf(book + at_, sizeof book - at_, "  %s %s\n", n, c); spin_unlock_irqrestore(&bl, f); }
static int say_(struct device *v, const char *c, int stage) { int i = to_platform_device(v)->id; if (i >= 4) { atomic_inc(&aside); return 0; } w(dev_name(v), c); return refuse == stage && i == 1 ? -EBUSY : 0; }
#define C(n, k) static int p_##n(struct device *v) { return say_(v, #n, k); }
C(suspend, 2) C(suspend_late, 3) C(suspend_noirq, 4) C(resume_noirq, 7) C(resume_early, 7) C(resume, 7) C(runtime_suspend, 9) C(runtime_resume, 9)
static int p_prepare(struct device *v) { int r = say_(v, "prepare", 1); return r ? r : to_platform_device(v)->id == 3; } static void p_complete(struct device *v) { say_(v, "complete", 9); }
static const struct dev_pm_ops ops = { .prepare = p_prepare, .complete = p_complete, .suspend = p_suspend, .resume = p_resume, .suspend_late = p_suspend_late, .resume_early = p_resume_early, .suspend_noirq = p_suspend_noirq, .resume_noirq = p_resume_noirq, .runtime_suspend = p_runtime_suspend, .runtime_resume = p_runtime_resume };
static int pr(struct platform_device *p) { pm_runtime_enable(&p->dev); return 0; } static void re(struct platform_device *p) { pm_runtime_disable(&p->dev); }
static struct platform_driver drv = { .probe = pr, .remove = re, .driver = { .name = "night", .pm = &ops } };
static int dom(struct device *v) { w("the domain", dev_name(v)); return pm_generic_suspend(v); } static int domr(struct device *v) { w("the domain wakes", dev_name(v)); return pm_generic_resume(v); }
static struct dev_pm_domain domain = { .ops = { .suspend = dom, .resume = domr, .suspend_late = pm_generic_suspend_late, .resume_early = pm_generic_resume_early, .suspend_noirq = pm_generic_suspend_noirq, .resume_noirq = pm_generic_resume_noirq } };
static int note(struct notifier_block *b, unsigned long e, void *p) { w("notice", e == PM_SUSPEND_PREPARE ? "before" : e == PM_POST_SUSPEND ? "after" : "other"); return refuse == 6 && e == PM_SUSPEND_PREPARE ? NOTIFY_BAD : NOTIFY_OK; } static struct notifier_block nb = { .notifier_call = note };
static int ss(void *x) { w("the last", "goes"); return refuse == 5 ? -EBUSY : 0; } static void sr(void *x) { w("the last", "comes"); } static const struct syscore_ops so = { .suspend = ss, .resume = sr }; static struct syscore sc = { .ops = &so };
static void lat(struct device *v, s32 x) { o("  tolerance asked: %d\n", x); }
static int one_(struct device *v, void *p) { if (!strncmp(dev_name(v), "night.", 6)) ++*(int *)p; return 0; } static void each(struct device *v, void *p) { one_(v, p); }
T(nights) {
  int n = 0;
  for (int i = 0; i < 6; i++) { struct platform_device *p = platform_device_alloc("night", i); if (!p) return; if (i == 1) p->dev.parent = &d[0]->dev; if (i == 5) p->dev.parent = &d[4]->dev; if (i >= 4) device_enable_async_suspend(&p->dev); if (platform_device_add(p)) { platform_device_put(p); return; } d[i] = p; }
  o("a link: %d\n", !!device_link_add(&d[2]->dev, &d[0]->dev, DL_FLAG_STATELESS)); o("a link aside: %d\n", !!device_link_add(&d[5]->dev, &d[4]->dev, DL_FLAG_STATELESS | DL_FLAG_PM_RUNTIME)); device_lock(&d[2]->dev); dev_pm_domain_set(&d[2]->dev, &domain); device_unlock(&d[2]->dev);
  SAY(platform_driver_register(&drv)); dev_pm_set_driver_flags(&d[3]->dev, DPM_FLAG_SMART_PREPARE | DPM_FLAG_MAY_SKIP_RESUME); SAY(device_init_wakeup(&d[0]->dev, true)); SAY(device_may_wakeup(&d[0]->dev)); SAY(device_set_wakeup_enable(&d[1]->dev, true));
  ws = wakeup_source_register(&d[0]->dev, "ours"); o("a source: %d\n", !!ws); SAY(register_pm_notifier(&nb)); register_syscore(&sc); dpm_for_each_dev(&n, each); o("nights among all devices: %d\n", n);
  SAY(dev_pm_qos_expose_latency_limit(&d[0]->dev, 100)); SAY(dev_pm_qos_expose_flags(&d[0]->dev, PM_QOS_FLAG_NO_POWER_OFF)); SAY(dev_pm_qos_flags(&d[0]->dev, PM_QOS_FLAG_NO_POWER_OFF)); d[1]->dev.power.set_latency_tolerance = lat; SAY(dev_pm_qos_expose_latency_tolerance(&d[1]->dev)); SAY(dev_pm_qos_update_user_latency_tolerance(&d[1]->dev, 7));
  SAY(device_pm_wait_for_dev(&d[1]->dev, &d[0]->dev)); at_ = 0;
}
T(nights_told) { static const char *const S[] = { "nobody", "prepare", "suspend", "late", "last interrupts off", "the last", "the notice", "waking" }; if (stage_ || refuse) o("refused at: %s\n", S[refuse]); o("%s", ""); for (char *p = book, *q; p < book + at_; p = q + 1) { q = strchr(p, '\n'); if (!q) break; o("%.*s\n", (int)(q - p), p); } at_ = 0; o("  aside: %d\n", atomic_xchg(&aside, 0)); }
T(nights_refuse) { refuse = refuse >= 7 ? 0 : refuse + 1; stage_ = 1; o("refuses at stage %d\n", refuse); }
T(nights_stir) { __pm_stay_awake(ws); pm_print_active_wakeup_sources(); o("pending %d\n", pm_wakeup_pending()); __pm_relax(ws); pm_wakeup_dev_event(&d[0]->dev, 30, false); o("a short time awake\n"); msleep(60); pm_wakeup_ws_event(ws, 20, true); msleep(40); int n = 0, i = wakeup_sources_read_lock(); struct wakeup_source *x; for_each_wakeup_source(x) if (!strcmp(x->name, "ours")) n++; wakeup_sources_read_unlock(i); o("ours among the sources: %d, events %lu, wakeups %lu\n", n, ws->event_count, ws->wakeup_count); }
/* the clock card's line wakes the machine out of idling: by itself the kernel waits there for an event of the firmware's, which QEMU gives only out of S3 */
T(nights_line) { static bool on; on = !on; if (on) SAY(enable_irq_wake(8)); else SAY(disable_irq_wake(8)); }
T(nights_gone) {
  unregister_syscore(&sc); SAY(unregister_pm_notifier(&nb)); wakeup_source_unregister(ws); dev_pm_qos_hide_latency_tolerance(&d[1]->dev); dev_pm_qos_hide_flags(&d[0]->dev); dev_pm_qos_hide_latency_limit(&d[0]->dev); platform_driver_unregister(&drv); device_lock(&d[2]->dev); dev_pm_domain_set(&d[2]->dev, NULL); device_unlock(&d[2]->dev); device_link_remove(&d[2]->dev, &d[0]->dev); device_link_remove(&d[5]->dev, &d[4]->dev); device_init_wakeup(&d[0]->dev, false); device_init_wakeup(&d[1]->dev, false);
  for (int i = 5; i >= 0; i--) platform_device_unregister(d[i]);
}
