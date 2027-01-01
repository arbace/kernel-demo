/* bpf in machine words, and frames made by hand; for the files that need them. Ours. */
#pragma clang diagnostic ignored "-Wunused-function"
#include <linux/bpf.h>
#include <linux/btf.h>
#include <linux/udp.h>
#include <linux/tcp.h>
typedef struct bpf_insn I;
#define N_(c, d, s_, o, i) ((I){ c, d, s_, o, i })
#define MOV(d, x) N_(0xbf, d, x, 0, 0)
#define SETI(d, i) N_(0xb7, d, 0, 0, i)
#define ADDI(d, i) N_(0x07, d, 0, 0, i)
#define LDW(d, x, o) N_(0x61, d, x, o, 0)
#define LDH(d, x, o) N_(0x69, d, x, o, 0)
#define LDB(d, x, o) N_(0x71, d, x, o, 0)
#define LDD(d, x, o) N_(0x79, d, x, o, 0)
#define STW(d, o, i) N_(0x62, d, 0, o, i)
#define STB(d, o, i) N_(0x72, d, 0, o, i)
#define STX(d, x, o) N_(0x63, d, x, o, 0)
#define JNE(d, i, o) N_(0x55, d, 0, o, i)
#define JEQ(d, i, o) N_(0x15, d, 0, o, i)
#define JGT(d, x, o) N_(0x2d, d, x, o, 0)
#define DO(f) N_(0x85, 0, 0, 0, BPF_FUNC_##f)
#define MAP(d, fd) N_(0x18, d, 1, 0, fd), N_(0, 0, 0, 0, 0)
#define OUT N_(0x95, 0, 0, 0, 0)
#define RET(i) SETI(0, i), OUT
static union bpf_attr at_; static char why[1 << 16];
static long bpf(int cmd) { return sys(bpf, cmd, &at_, sizeof at_); }
#define ZERO memset(&at_, 0, sizeof at_)
static long load_(const char *w, int type, int expected, const I *p, int n) {
  ZERO; at_.prog_type = type; at_.expected_attach_type = expected; at_.insns = (u64)p; at_.insn_cnt = n; at_.license = (u64)"GPL"; memcpy(at_.prog_name, "ours", 4); long r = bpf(BPF_PROG_LOAD);
  if (r < 0) { at_.log_buf = (u64)why; at_.log_size = sizeof why; at_.log_level = 1; why[0] = 0; bpf(BPF_PROG_LOAD); s(w); s(": refused "); num(r); s(" "); long e = length(why), k = e > 300 ? e - 300 : 0; for (; k < e; k++) put(why[k] < 32 ? ' ' : why[k]); end(); } else { s(w); s(": taken"); end(); } return r;
}
#define LOAD(w, type, expected, ...) ({ const I p_[] = { __VA_ARGS__ }; load_(w, type, expected, p_, sizeof p_ / sizeof *p_); })
static long a_map(const char *w, int type, int key, int value, int n) { ZERO; at_.map_type = type; at_.key_size = key; at_.value_size = value; at_.max_entries = n; long r = bpf(BPF_MAP_CREATE); if (r < 0) tell(w, r); return r; }
static long put_(long m, const void *k, const void *v, u64 fl) { ZERO; at_.map_fd = m; at_.key = (u64)k; at_.value = (u64)v; at_.flags = fl; return bpf(BPF_MAP_UPDATE_ELEM); }
static long get_(long m, const void *k, void *v) { ZERO; at_.map_fd = m; at_.key = (u64)k; at_.value = (u64)v; return bpf(BPF_MAP_LOOKUP_ELEM); }
static long del_(long m, const void *k) { ZERO; at_.map_fd = m; at_.key = (u64)k; return bpf(BPF_MAP_DELETE_ELEM); }
static long att(long target, long prog, int type, int fl) { ZERO; at_.target_fd = target; at_.attach_bpf_fd = prog; at_.attach_type = type; at_.attach_flags = fl; return bpf(BPF_PROG_ATTACH); }
static long det(long target, long prog, int type) { ZERO; at_.target_fd = target; at_.attach_bpf_fd = prog; at_.attach_type = type; return bpf(BPF_PROG_DETACH); }
static long link_(long prog, long target, int type) { ZERO; at_.link_create.prog_fd = prog; at_.link_create.target_fd = target; at_.link_create.attach_type = type; return bpf(BPF_LINK_CREATE); }
static long link_info(const char *w, long l) { static u8 b[256]; memset(b, 0, 256); ZERO; at_.info.bpf_fd = l; at_.info.info_len = 256; at_.info.info = (u64)b; long r = bpf(BPF_OBJ_GET_INFO_BY_FD); tell(w, r, at_.info.info_len, r ? 0 : *(u32 *)b); return r; }
static u8 frame[4096], back[8192];
static long run(const char *w, long prog, long n, int repeat, int fl, void *ctx, int cn) { ZERO; at_.test.prog_fd = prog; at_.test.data_in = n ? (u64)frame : 0; at_.test.data_size_in = n; if (n && !(fl & BPF_F_TEST_XDP_LIVE_FRAMES)) { at_.test.data_out = (u64)back; at_.test.data_size_out = sizeof back; if (cn && !(fl & 1 << 30)) at_.test.ctx_out = (u64)(back + 6000), at_.test.ctx_size_out = 1000; } at_.test.repeat = repeat; at_.test.flags = fl & ~(1 << 30); at_.test.ctx_in = (u64)ctx; at_.test.ctx_size_in = cn; long r = bpf(BPF_PROG_TEST_RUN); if (w) { s(w); tell("", r, at_.test.retval, at_.test.data_size_out, at_.test.ctx_size_out); } return r; }
static u16 check(const void *p, long n, u32 c) { const u8 *b = p; for (long i = 0; i + 1 < n; i += 2) c += b[i] << 8 | b[i + 1]; if (n & 1) c += b[n - 1] << 8; while (c >> 16) c = (c & 0xffff) + (c >> 16); return swap2(~c); }
/* a frame: Ethernet, tags, a head of four or six, udp or tcp or anything */
static int eth(int type, const u8 *to) { memset(frame, 0, sizeof frame); if (to) memcpy(frame, to, 6); frame[6] = 2; frame[11] = 9; frame[12] = type >> 8; frame[13] = type; return 14; }
static u32 partsum(const u8 *p, int n) { u32 c = 0; for (int i = 0; i < n; i += 2) c += p[i] << 8 | p[i + 1]; return c; }
static int ip_head(int at_byte, int six, int proto, int body, addr_t f, addr_t t) { u8 *h = frame + at_byte; if (six) { h[0] = 0x60; h[4] = body >> 8; h[5] = body; h[6] = proto; h[7] = 64; memcpy(h + 8, &f.v6.sin6_addr, 16); memcpy(h + 24, &t.v6.sin6_addr, 16); return at_byte + 40; } h[0] = 0x45; int n = 20 + body; h[2] = n >> 8; h[3] = n; h[8] = 64; h[9] = proto; memcpy(h + 12, &f.v4.sin_addr, 4); memcpy(h + 16, &t.v4.sin_addr, 4); *(u16 *)(h + 10) = check(h, 20, 0); return at_byte + 20; }
static int udp_(int k, int six, u16 sp, u16 dp, int n, addr_t f, addr_t t) { int b = ip_head(k, six, 17, 8 + n, f, t); u8 *u = frame + b; u[0] = sp >> 8; u[1] = sp; u[2] = dp >> 8; u[3] = dp; u[4] = (8 + n) >> 8; u[5] = 8 + n; for (int i = 0; i < n; i++) u[8 + i] = 'a' + i % 26; u32 c = (six ? partsum((void *)&f.v6.sin6_addr, 16) + partsum((void *)&t.v6.sin6_addr, 16) : partsum((void *)&f.v4.sin_addr, 4) + partsum((void *)&t.v4.sin_addr, 4)) + 17 + 8 + n; *(u16 *)(u + 6) = check(u, 8 + n, c); return b + 8 + n; }
static int tcp_(int k, int six, u16 sp, u16 dp, u32 seq, u32 ack, int fl, int n, addr_t f, addr_t t) { int b = ip_head(k, six, 6, 20 + n, f, t); u8 *u = frame + b; u[0] = sp >> 8; u[1] = sp; u[2] = dp >> 8; u[3] = dp; *(u32 *)(u + 4) = swap4(seq); *(u32 *)(u + 8) = swap4(ack); u[12] = 0x50; u[13] = fl; u[14] = 0x20; for (int i = 0; i < n; i++) u[20 + i] = 'a' + i % 26; u32 c = (six ? partsum((void *)&f.v6.sin6_addr, 16) + partsum((void *)&t.v6.sin6_addr, 16) : partsum((void *)&f.v4.sin_addr, 4) + partsum((void *)&t.v4.sin_addr, 4)) + 6 + 20 + n; *(u16 *)(u + 16) = check(u, 20 + n, c); return b + 20 + n; }

