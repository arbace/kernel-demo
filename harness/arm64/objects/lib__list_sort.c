#include "h.h"
struct list_head { struct list_head *next, *prev; }; struct item { int key, was; struct list_head at; };
void list_sort(void *, struct list_head *, int (*)(void *, const struct list_head *, const struct list_head *));
static struct item *of(const struct list_head *p) { return (struct item *)((char *)p - __builtin_offsetof(struct item, at)); }
static int by(void *p, const struct list_head *a, const struct list_head *b) { ++*(long *)p; return of(a)->key > of(b)->key; }
int main(void)
{
	static struct item t[260]; long calls = 0;
	for (int n = 0; n < 260; n += 1 + n / 9) {
		struct list_head h = { &h, &h };
		for (int i = 0; i < n; i++) { t[i].key = rnd() % 40; t[i].was = i; t[i].at.prev = h.prev; t[i].at.next = &h; h.prev->next = &t[i].at; h.prev = &t[i].at; }
		list_sort(&calls, &h, by); int k = 0; struct list_head *q = &h;
		for (struct list_head *p = h.next; p != &h; q = p, p = p->next, k++) { if (p->prev != q) printf("a broken way back\n"); if (q != &h && (of(q)->key > of(p)->key || (of(q)->key == of(p)->key && of(q)->was > of(p)->was))) printf("out of order\n"); add(of(p)->key * 1000 + of(p)->was); }
		if (k != n) printf("%d of %d left\n", k, n);
	}
	add(calls); said("lists"); return 0;
}
