/* Programs put at functions, trace points and the security hooks: what each was given and what it answered. Ours. */
#include "deep.h"
#include <linux/bpf_perf_event.h>
struct linux_binprm; struct file; struct path; struct kernfs_iattrs; struct inode { u64 i_ino; u16 i_mode; } KTYPE; struct dentry { struct inode *d_inode; } KTYPE; struct file { u32 f_flags; struct inode *f_inode; } KTYPE;
u32 want; u64 e_getpgid[8], e_exit[6], e_mod[3], e_lsm[8], e_tp[4], e_raw[4], e_kp[5], e_krp[3], e_trace[4], e_perf[3], e_stack[6], e_sess[4], e_user[6]; char w_path[64], w_text[80], w_user[32];
MAP(stacks, BPF_MAP_TYPE_STACK_TRACE, 4, 80, 64); MAP(evs, BPF_MAP_TYPE_PERF_EVENT_ARRAY, 4, 4, 2); MAP(istore, BPF_MAP_TYPE_INODE_STORAGE, 4, 8, 0, BPF_F_NO_PREALLOC, "", "int", "long"); int u1; long u2;
#define MINE ((u32)(bpf_get_current_pid_tgid() >> 32) == want)
SEC("fentry/__x64_sys_getpgid") int t_in(u64 *c) { if (!MINE) return 0; e_getpgid[0]++; e_getpgid[1] = bpf_get_attach_cookie(c); e_getpgid[2] = bpf_get_func_arg_cnt(c); u64 v = 0; e_getpgid[3] = bpf_get_func_arg(c, 0, &v); e_getpgid[4] = v != 0; e_getpgid[5] = bpf_get_func_arg(c, 5, &v); e_getpgid[6] = bpf_get_func_ip(c) != 0; e_getpgid[7] = bpf_get_stackid(c, &stacks, 0) < 64; return 0; }
SEC("fexit/__x64_sys_getpgid") int t_out(u64 *c) { if (!MINE) return 0; u64 v = 0; e_exit[0]++; e_exit[1] = bpf_get_func_ret(c, &v); e_exit[2] = v == want || (s64)v < 0; e_exit[3] = (s64)c[1] < 0; static u64 st[8]; e_exit[4] = bpf_get_stack(c, st, 24, 0); e_exit[5] = st[0] != 0; return 0; }
SEC("fmod_ret/bpf_modify_return_test_tp") int t_mod(u64 *c) { e_mod[0]++; return 0; }
SEC("lsm/file_open") int l_open(u64 *c) { struct file *f = (void *)c[0]; if (!MINE) return 0; e_lsm[0]++; e_lsm[1] = f->f_flags; e_lsm[2] = f->f_inode->i_mode; return 0; }
SEC("lsm/file_mprotect") int l_prot(u64 *c) { if (!MINE) return 0; e_lsm[3]++; e_lsm[4] = c[1]; return c[1] == 5 ? -13 : 0; }
SEC("lsm/inode_mkdir") int l_mkdir(u64 *c) { if (!MINE) return 0; e_lsm[5]++; e_lsm[6] = c[2]; return -30; }
SEC("lsm/inode_unlink") int l_unlink(u64 *c) { if (!MINE) return 0; struct dentry *d = (void *)c[1]; struct inode *i = d->d_inode; if (!i) return 0; long *p = bpf_inode_storage_get(&istore, i, 0, BPF_LOCAL_STORAGE_GET_F_CREATE); if (p) { *p += 1; e_lsm[7] = *p; } return -1; }
SEC("tp_btf/sys_enter") int t_btf(u64 *c) { if (!MINE || c[1] != 121) return 0; e_tp[0]++; e_tp[1] = bpf_get_attach_cookie(c); return 0; }
SEC("raw_tp/sys_exit") int t_raw(u64 *c) { if (!MINE || (s64)c[1] != -3) return 0; e_raw[0]++; e_raw[1] = c[1]; e_raw[2] = bpf_get_attach_cookie(c); return 0; }
struct pt_regs_ { u64 r15, r14, r13, r12, bp, bx, r11, r10, r9, r8, ax, cx, dx, si, di, orig, ip, cs, flags, sp, ss; };
SEC("kprobe/find_get_pid") int k_in(struct pt_regs_ *r) { if (!MINE) return 0; e_kp[0]++; e_kp[1] = r->di; e_kp[2] = bpf_get_attach_cookie(r); e_kp[3] = bpf_get_func_ip(r) != 0; e_kp[4] = bpf_get_stackid(r, &stacks, 0) < 64; return 0; }
SEC("kretprobe/__x64_sys_getpgid") int k_out(struct pt_regs_ *r) { if (!MINE) return 0; e_krp[0]++; e_krp[1] = r->ax == want || (s64)r->ax < 0; return 0; }
struct enter_ { u64 common; u64 nr; u64 a[6]; }; SEC("tracepoint/syscalls/sys_enter_getpgid") int t_cat(struct enter_ *c) { if (!MINE) return 0; e_trace[0]++; e_trace[1] = c->nr & 0xffffffff; e_trace[2] = c->a[0]; e_trace[3] = bpf_get_attach_cookie(c); u32 k = 0, v = 7; bpf_perf_event_output(c, &evs, 0, &v, 4); return 0; }
SEC("perf_event") int t_perf(struct bpf_perf_event_data *c) { e_perf[0] = 1; e_perf[1] = c->sample_period; e_perf[2] = bpf_get_attach_cookie(c); return 0; }
SEC("lsm.s/bprm_committed_creds") int l_exec(u64 *c) { e_user[0]++; return 0; }
SEC("tp_btf/sched_process_exit") int t_exit(u64 *c) { struct task_struct *t = (void *)c[0]; if (t->group_leader->pid == want + 1) e_tp[2]++; bpf_probe_read_kernel_str(w_text, 16, t->comm); return 0; }
SEC("fentry.s/__x64_sys_setpgid") int t_user(u64 *c) { if (!MINE) return 0; struct pt_regs_ *r = (void *)c[0]; u64 a = 0; bpf_probe_read_kernel(&a, 8, &r->si); e_user[1] = bpf_copy_from_user(w_user, 16, (void *)a); e_user[2] = bpf_probe_read_user(&e_user[3], 8, (void *)a); e_user[4] = bpf_probe_read_user_str(w_user + 16, 16, (void *)a); return 0; }
SEC("lsm/file_open") int bad_lsm(u64 *c) { return 5; }
SEC("fentry/__x64_sys_getpgid") int bad_arg(u64 *c) { return c[7]; }
SEC("lsm/file_open") int bad_write(u64 *c) { *(u32 *)c[0] = 1; return 0; }
SEC("tp_btf/sys_enter") int bad_field(u64 *c) { return *(u64 *)(c[0] + 100000); }
