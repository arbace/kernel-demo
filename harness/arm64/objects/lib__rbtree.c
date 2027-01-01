#include "h.h"
struct rb_node { ul up; struct rb_node *right, *left; }; struct rb_root { struct rb_node *top; }; struct item { struct rb_node n; long key; bool in; };
void rb_insert_color(struct rb_node *, struct rb_root *), rb_erase(struct rb_node *, struct rb_root *), rb_replace_node(struct rb_node *, struct rb_node *, struct rb_root *); struct rb_node *rb_next(const struct rb_node *), *rb_prev(const struct rb_node *), *rb_first_postorder(const struct rb_root *), *rb_next_postorder(const struct rb_node *);
/* the black height, or -1: two reds together, an order or a height broken */
static int height(struct rb_node *p, struct rb_node *up, bool red) {
	if (!p) return 0; bool r = !(p->up & 1); if ((struct rb_node *)(p->up & ~3ul) != up || (r && red)) return -1;
	int a = height(p->left, p, r), b = height(p->right, p, r); return a < 0 || a != b ? -1 : a + !r; }
/* the tree whose nodes are a list too, with the first one kept: what the kernel's timers of nanoseconds stand in */
struct lnode { struct rb_node n; struct lnode *prev, *next; }; struct lroot { struct rb_root r; struct lnode *first; }; bool rb_erase_linked(struct lnode *, struct lroot *);
static void linked(void)
{
	static struct { struct lnode n; long key; bool in; } t[300]; typedef typeof(&t[0]) item; struct lroot root = { 0 }; int in = 0;
	for (int k = 0; k < 6000; k++) {
		item x = rnd() % 3 || !root.first ? &t[rnd() % 300] : (item)root.first;
		if (x->in) { bool more = rb_erase_linked(&x->n, &root); in--; if (more != (in > 0) || x->n.prev || x->n.next || x->n.n.up != (ul)&x->n.n) printf("an erase says %d after %d\n", more, k); add(more); }
		else {
			x->key = rnd() % 500; struct rb_node **at = &root.r.top, *up = 0; struct lnode *l = 0; bool left = 1;
			while (*at) { up = *at; if (x->key < ((item)up)->key) at = &up->left, left = 1; else at = &up->right, left = 0; }
			l = (struct lnode *)up; x->n.n = (struct rb_node) { (ul)up }; *at = &x->n.n;
			if (!l) x->n.prev = x->n.next = 0, root.first = &x->n;
			else if (left) { x->n.next = l; x->n.prev = l->prev; if (l->prev) l->prev->next = &x->n; else root.first = &x->n; l->prev = &x->n; }
			else { x->n.prev = l; x->n.next = l->next; if (l->next) l->next->prev = &x->n; l->next = &x->n; }
			rb_insert_color(&x->n.n, &root.r); in++; }
		x->in = !x->in; if (height(root.r.top, 0, 1) < 0) { printf("broken after %d\n", k); return; }
		long last = -1; int n = 0; struct lnode *q = 0; for (struct lnode *p = root.first; p; q = p, p = p->next, n++) { if (((item)p)->key < last || p->prev != q || rb_next(&p->n) != &p->next->n) printf("the list broken after %d\n", k); add(last = ((item)p)->key); }
		if (n != in) printf("%d of %d in the list after %d\n", n, in, k);
	}
}
int main(void)
{
	static struct item t[400]; struct rb_root root = { 0 };
	for (int i = 0; i < 400; i++) t[i].key = rnd() % 1000 * 400 + i;
	for (int k = 0; k < 4000; k++) {
		struct item *x = &t[rnd() % 400];
		if (x->in) rb_erase(&x->n, &root);
		else { struct rb_node **at = &root.top, *up = 0; while (*at) { up = *at; at = x->key < ((struct item *)up)->key ? &up->left : &up->right; } x->n = (struct rb_node) { (ul)up }; *at = &x->n; rb_insert_color(&x->n, &root); }
		x->in = !x->in;
		if (k % 50 == 0) {
			if (height(root.top, 0, 1) < 0) { printf("broken after %d\n", k); return 1; }
			struct rb_node *p = root.top; while (p && p->left) p = p->left; long last = -1; struct rb_node *q = 0;
			for (; p; q = p, p = rb_next(p)) { long key = ((struct item *)p)->key; if (key <= last || rb_prev(p) != q) printf("the order broken after %d\n", k); add(last = key); }
			for (p = rb_first_postorder(&root); p; p = rb_next_postorder(p)) add(((struct item *)p)->key);
		}
	}
	linked(); said("trees"); return 0;
}
