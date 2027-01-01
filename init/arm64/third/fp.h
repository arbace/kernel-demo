/* The vector registers as a whole, by hand: this program's C never touches them (-mgeneral-regs-only). */
typedef struct { u64 v[64]; u64 fpcr, fpsr; } vecs;
void load_vecs(const vecs *), store_vecs(vecs *);
asm(".text\n.arch_extension fp\n.arch_extension simd\n.type load_vecs, %function\nload_vecs:\n add x3, x0, #512\n ldp x1, x2, [x3]\n msr fpcr, x1\n msr fpsr, x2\n"
    " ld1 {v0.2d-v3.2d}, [x0], #64\n ld1 {v4.2d-v7.2d}, [x0], #64\n ld1 {v8.2d-v11.2d}, [x0], #64\n ld1 {v12.2d-v15.2d}, [x0], #64\n ld1 {v16.2d-v19.2d}, [x0], #64\n ld1 {v20.2d-v23.2d}, [x0], #64\n ld1 {v24.2d-v27.2d}, [x0], #64\n ld1 {v28.2d-v31.2d}, [x0]\n ret\n"
    ".type store_vecs, %function\nstore_vecs:\n mrs x1, fpcr\n mrs x2, fpsr\n add x3, x0, #512\n stp x1, x2, [x3]\n"
    " st1 {v0.2d-v3.2d}, [x0], #64\n st1 {v4.2d-v7.2d}, [x0], #64\n st1 {v8.2d-v11.2d}, [x0], #64\n st1 {v12.2d-v15.2d}, [x0], #64\n st1 {v16.2d-v19.2d}, [x0], #64\n st1 {v20.2d-v23.2d}, [x0], #64\n st1 {v24.2d-v27.2d}, [x0], #64\n st1 {v28.2d-v31.2d}, [x0]\n ret\n");
static void pattern(vecs *p, u64 seed) { for (int i = 0; i < 64; i++) p->v[i] = seed * 0x0101010101010101 + i; p->fpcr = seed & 1 ? 0x400000 : 0xc00000; p->fpsr = seed & 1 ? 0x10 : 0x08000001; }
static long differ(const vecs *a, const vecs *b) { long n = 0; const u64 *x = (void *)a, *y = (void *)b; for (int i = 0; i < 66; i++) n += x[i] != y[i]; return n; }
static u64 tls(void) { u64 v; asm volatile("mrs %0, tpidr_el0" : "=r"(v)); return v; }
static void set_tls(u64 v) { asm volatile("msr tpidr_el0, %0" :: "r"(v)); }
