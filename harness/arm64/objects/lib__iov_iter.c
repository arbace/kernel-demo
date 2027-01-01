/* bare. Our own writing: pieces of memory walked as one: copies in and out, steps on and back, zeros, against a flat copy; a user's pieces with copies that stop short. */
#include "bare.h"
struct piece_ { void *at; ul n; }; struct iov_iter { u8 type; bool nofault, source; ul off; const struct piece_ *p; ul count; ul segs; ul more[4]; };
ul _copy_to_iter(const void *, ul, struct iov_iter *), _copy_from_iter(void *, ul, struct iov_iter *), iov_iter_zero(ul, struct iov_iter *), iov_iter_single_seg_count(const struct iov_iter *), iov_iter_alignment(const struct iov_iter *), iov_iter_gap_alignment(const struct iov_iter *);
void iov_iter_kvec(struct iov_iter *, unsigned, const struct piece_ *, ul, ul), iov_iter_init(struct iov_iter *, unsigned, const struct piece_ *, ul, ul), iov_iter_discard(struct iov_iter *, unsigned, ul), iov_iter_advance(struct iov_iter *, ul), iov_iter_revert(struct iov_iter *, ul); int iov_iter_npages(const struct iov_iter *, int), import_ubuf(int, void *, ul, struct iov_iter *);
static ul left; static ul part(void *d, const void *s, ul n) { ul k = left < n ? left : n; left -= k; memcpy(d, s, k); return n - k; }
ul __arch_copy_to_user(void *d, const void *s, ul n) { return part(d, s, n); } ul __arch_copy_from_user(void *d, const void *s, ul n) { return part(d, s, n); } ul __arch_clear_user(void *d, ul n) { ul k = left < n ? left : n; left -= k; memset(d, 0, k); return n - k; }
void __check_object_size(const void *p, ul n, bool to) {} void validate_usercopy_range(const void *p, ul n) {}
static u8 mem[9000], flat[9000], buf[9000]; static struct piece_ v[24];
int main(void)
{
	for (int k = 0; k < 2500; k++) {
		int n = 1 + rnd() % 20, kind = rnd() % 4; ul total = 0, at = rnd() % 64; for (int i = 0; i < n; i++) { ul len = rnd() % 5 ? rnd() % 200 : 0; v[i] = (struct piece_) { mem + at, len }; total += len; at += len + rnd() % 30; }
		if (kind == 2) { v[0].n = total = rnd() % 4000; v[0].at = mem + rnd() % 99; n = 1; }
		for (int i = 0; i < 9000; i++) mem[i] = i * 7 + k, buf[i] = i * 13 + k; ul f = 0; for (int i = 0; i < n; i++) for (ul j = 0; j < v[i].n; j++) flat[f++] = ((u8 *)v[i].at)[j];
		struct iov_iter it = { 0 }; bool out = rnd() & 1; ul pos = 0;
		if (kind == 0) iov_iter_init(&it, out ? 0 : 1, v, n, total); else if (kind == 2) add(import_ubuf(out ? 0 : 1, v[0].at, total, &it)); else iov_iter_kvec(&it, out ? 0 : 1, v, n, total);
		add(iov_iter_npages(&it, 9)); add(iov_iter_alignment(&it) & 63); add(iov_iter_single_seg_count(&it));
		for (int j = 0; j < 12; j++) {
			ul want = rnd() % 300, room = total - pos, got; left = rnd() % 5 ? ~0ul : rnd() % 200;
			switch (rnd() % 5) {
			case 0: want = want < room ? want : room; iov_iter_advance(&it, want); pos += want; break;
			case 1: want = want < pos ? want : pos; iov_iter_revert(&it, want); pos -= want; break;
			case 2: if (out) { got = iov_iter_zero(want, &it); memset(flat + pos, 0, got); pos += got; add(got); break; } /* fallthrough */
			default: got = out ? _copy_to_iter(buf + j, want, &it) : _copy_from_iter(buf, want, &it); if (got > room || (kind & 1 && got != (want < room ? want : room))) printf("%lu of %lu, %lu left\n", got, want, room);
				if (out) memcpy(flat + pos, buf + j, got); else { if (memcmp(flat + pos, buf, got)) printf("other bytes at %lu\n", pos); memcpy(buf, flat, 300); } pos += got; add(got); }
			if (it.count != total - pos) { printf("%lu left, not %lu\n", it.count, total - pos); return 1; } }
		f = 0; for (int i = 0; i < n; i++) for (ul j = 0; j < v[i].n; j++, f++) if (flat[f] != ((u8 *)v[i].at)[j]) { printf("kind %d: byte %lu\n", kind, f); return 1; } add(pos); adds(flat, total); }
	struct iov_iter d; iov_iter_discard(&d, 0, 1000); add(_copy_to_iter(buf, 300, &d)); iov_iter_advance(&d, 100); add(d.count); said("pieces"); return 0;
}
