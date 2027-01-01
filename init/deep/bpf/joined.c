/* Programs before, after and in place of other programs; the kernel's table of functions made of programs. Ours. */
#include "deep.h"
struct sk_buff; struct bpf_dummy_ops_state { int val; } KTYPE; struct dargs { u64 *a; }; u64 j_in[10], j_out[10], j_sess[6], j_target[4], j_new[2], j_ops[12]; char w_ops[16];
KF bool bpf_session_is_return(void *ctx); KF u64 *bpf_session_cookie(void *ctx);
__attribute__((noinline)) int helped(u64 a, int b) { asm volatile("" : "+r"(b)); return a + b; }
SEC("tc") int a_target(struct __sk_buff *c) { j_target[0]++; j_target[1] = helped(40, 2); return 17; }
SEC("tc") int a_second(struct __sk_buff *c) { return 5; }
SEC("pfentry/a_target") int b_in(u64 *c) { j_in[0]++; j_in[1] = bpf_get_func_arg_cnt(c); u64 v = 0; j_in[2] = bpf_get_func_arg(c, 0, &v); j_in[3] = v != 0; j_in[4] = bpf_get_func_arg(c, 3, &v); j_in[5] = bpf_get_func_ip(c) != 0; j_in[6] = bpf_get_attach_cookie(c); return 0; }
SEC("pfexit/a_target") int b_out(u64 *c) { j_out[0]++; u64 v = 0; j_out[1] = bpf_get_func_ret(c, &v); j_out[2] = v; j_out[3] = c[1]; return 0; }
SEC("pfexit/a_target:helped") int b_help(u64 *c) { j_out[4]++; j_out[5] = c[0]; j_out[6] = (int)c[1]; j_out[7] = (int)c[2]; return 0; }
SEC("pfsession/a_target") int b_sess(u64 *c) { u64 *k = bpf_session_cookie(c); if (bpf_session_is_return(c)) { j_sess[0]++; j_sess[1] = *k; } else { j_sess[2]++; *k = 4040; } return 0; }
SEC("freplace/a_target:helped") int c_new(u64 a, int b) { j_new[0]++; j_new[1] = a * 100 + b; return a * 1000 + b; }
SEC("pfentry/a_second") int bad_cookie(u64 *c) { return *(u64 *)c[9]; }
SEC("struct_ops/bpf_dummy_ops/test_1") int o_one(u64 *c) { struct bpf_dummy_ops_state *s = (void *)c[0]; j_ops[0]++; if (!s) return 0xf2f3f4; j_ops[1] = s->val; s->val = 0x5a; return 0x1234; }
SEC("struct_ops/bpf_dummy_ops/test_2") int o_two(u64 *c) { j_ops[2]++; j_ops[3] = (int)c[1]; j_ops[4] = (u16)c[2]; j_ops[5] = (u8)c[3]; j_ops[6] = c[4]; return 0; }
SEC("struct_ops/tcp_congestion_ops/ssthresh") u32 o_ss(u64 *c) { return 7; }
SEC("struct_ops/tcp_congestion_ops/undo_cwnd") u32 o_undo(u64 *c) { return 9; }
SEC("struct_ops/tcp_congestion_ops/cong_avoid") void o_avoid(u64 *c) { }
SEC("struct_ops/tcp_congestion_ops/init") void o_init(u64 *c) { j_ops[8]++; }
