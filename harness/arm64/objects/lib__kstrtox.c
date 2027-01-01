#include "h.h"
int kstrtoull(const char *, unsigned, ul *), kstrtoll(const char *, unsigned, long *), kstrtouint(const char *, unsigned, unsigned *), kstrtoint(const char *, unsigned, int *), kstrtou16(const char *, unsigned, u16 *), kstrtos16(const char *, unsigned, short *), kstrtou8(const char *, unsigned, u8 *), kstrtos8(const char *, unsigned, signed char *), kstrtobool(const char *, bool *);
int main(void)
{
	static const char *const s[] = { "0", "12", "-12", "+7", "0x1f", "0X1F\n", "017", "18446744073709551615", "18446744073709551616", "9223372036854775807", "-9223372036854775808", "-9223372036854775809", "4294967295", "4294967296", "-2147483648", "65535", "65536", "-32769", "255", "256", "-129", "", " 1", "1 ", "0x", "zz", "1z", "08", "\n", "-", "y", "n", "on", "off", "of", "T", "F" };
	static const unsigned bases[] = { 0, 2, 8, 10, 16, 36 }; int count = sizeof s / sizeof *s;
	for (int i = 0; i < count; i++) {
		for (int b = 0; b < 6; b++) {
			ul u = 1; long l = 2; unsigned w = 3; int d = 4; u16 h = 5; short t = 6; u8 c = 7; signed char e = 8;
			int r[8] = { kstrtoull(s[i], bases[b], &u), kstrtoll(s[i], bases[b], &l), kstrtouint(s[i], bases[b], &w), kstrtoint(s[i], bases[b], &d), kstrtou16(s[i], bases[b], &h), kstrtos16(s[i], bases[b], &t), kstrtou8(s[i], bases[b], &c), kstrtos8(s[i], bases[b], &e) };
			adds(r, sizeof r); add(u); add(l); add(w); add(d); add(h); add(t); add(c); add(e); if (b == 0) printf("%d:%ld ", r[1], l);
		}
		bool y = 0; int r = kstrtobool(s[i], &y); add(r); add(y);
	}
	printf("\n"); said("numbers"); return 0;
}
