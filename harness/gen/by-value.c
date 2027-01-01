/* Structures given by value in the places the ABI has for them, which gcc and rustc read differently for some (printed by c2r and run as a unit is; plan/KHARNESS.md, "Old bytes"). c2r refuses
   low_given and wide_given by name; with C2R_FAULT=by-value it prints them. Our own text. */
struct low { unsigned char tag; struct { unsigned int low : 5, high : 7; } in; } __attribute__((packed));
struct three { struct { unsigned char t; unsigned short v; } __attribute__((packed)) e[3]; };
struct wide { unsigned long a : 9, b : 20; } __attribute__((aligned(16)));
long low_given(struct low s, int n) { return s.tag + s.in.low * 3 + s.in.high * 5 + n; }
long three_given(struct three s, int n) { return s.e[0].t + s.e[1].v * 3L + s.e[2].v * 5L + n; }
long wide_given(int n, struct wide s, int m) { return s.a + s.b * 3L + n * 5L + m; }

