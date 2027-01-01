#include "h.h"
#define A const ul *
ul _find_first_bit(A, ul), _find_first_and_bit(A, A, ul), _find_first_andnot_bit(A, A, ul), _find_first_zero_bit(A, ul), _find_next_bit(A, ul, ul), __find_nth_bit(A, ul, ul), __find_nth_and_bit(A, A, ul, ul), _find_next_and_bit(A, A, ul, ul), _find_next_andnot_bit(A, A, ul, ul), _find_next_or_bit(A, A, ul, ul), _find_next_zero_bit(A, ul, ul), _find_last_bit(A, ul), find_next_clump8(ul *, A, ul, ul);
int main(void)
{
	for (int i = 0; i < 600; i++) {
		ul a[5], b[5]; for (int j = 0; j < 5; j++) { a[j] = i % 3 ? some(j + i) : rnd() & rnd() & rnd(); b[j] = i % 4 ? some(j + i + 1) : i % 8 ? 0 : ~0ul; } ul n = rnd() % 321, o = rnd() % 330, c = 0;
		add(_find_first_bit(a, n)); add(_find_first_and_bit(a, b, n)); add(_find_first_andnot_bit(a, b, n)); add(_find_first_zero_bit(b, n)); add(_find_next_bit(a, n, o)); add(__find_nth_bit(a, n, o & 31)); add(__find_nth_and_bit(a, b, n, o & 15));
		add(_find_next_and_bit(a, b, n, o)); add(_find_next_andnot_bit(a, b, n, o)); add(_find_next_or_bit(a, b, n, o)); add(_find_next_zero_bit(b, n, o)); add(_find_last_bit(a, n)); add(find_next_clump8(&c, a, 320, o & ~7ul)); add(c);
		ul k = 0; for (ul p = _find_first_bit(a, n); p < n; p = _find_next_bit(a, n, p + 1)) { k++; if (!(a[p / 64] >> p % 64 & 1)) printf("no bit at %lu\n", p); } for (ul p = 0; p < n; p++) k -= a[p / 64] >> p % 64 & 1; if (k) printf("%ld bits lost\n", k);
	}
	said("bits"); return 0;
}
