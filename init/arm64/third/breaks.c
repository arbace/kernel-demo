/* brk with thirty numbers, a debugger's and those a kernel may keep for itself: from a program each is a trap at its own address. */
#include "tries.h"
asm(".text\n"
  "bk0: brk #0\n ret\n"
  "bk1: brk #1\n ret\n"
  "bk2: brk #2\n ret\n"
  "bk3: brk #3\n ret\n"
  "bk4: brk #4\n ret\n"
  "bk5: brk #5\n ret\n"
  "bk6: brk #6\n ret\n"
  "bk7: brk #7\n ret\n"
  "bk8: brk #8\n ret\n"
  "bk9: brk #9\n ret\n"
  "bkc: brk #12\n ret\n"
  "bk100: brk #256\n ret\n"
  "bk101: brk #257\n ret\n"
  "bk102: brk #258\n ret\n"
  "bk300: brk #768\n ret\n"
  "bk400: brk #1024\n ret\n"
  "bk401: brk #1025\n ret\n"
  "bk5ff: brk #1535\n ret\n"
  "bk800: brk #2048\n ret\n"
  "bk801: brk #2049\n ret\n"
  "bk900: brk #2304\n ret\n"
  "bk9ff: brk #2559\n ret\n"
  "bk5500: brk #21760\n ret\n"
  "bk5512: brk #21778\n ret\n"
  "bk8000: brk #32768\n ret\n"
  "bk8200: brk #33280\n ret\n"
  "bkc470: brk #50288\n ret\n"
  "bkc474: brk #50292\n ret\n"
  "bkf000: brk #61440\n ret\n"
  "bkffff: brk #65535\n ret\n");
extern char bk0[], bk1[], bk2[], bk3[], bk4[], bk5[], bk6[], bk7[], bk8[], bk9[], bkc[], bk100[], bk101[], bk102[], bk300[], bk400[], bk401[], bk5ff[], bk800[], bk801[], bk900[], bk9ff[], bk5500[], bk5512[], bk8000[], bk8200[], bkc470[], bkc474[], bkf000[], bkffff[];
static const struct { int n; void *f; } all[] = { { 0, bk0 }, { 1, bk1 }, { 2, bk2 }, { 3, bk3 }, { 4, bk4 }, { 5, bk5 }, { 6, bk6 }, { 7, bk7 }, { 8, bk8 }, { 9, bk9 }, { 12, bkc }, { 256, bk100 }, { 257, bk101 }, { 258, bk102 }, { 768, bk300 }, { 1024, bk400 }, { 1025, bk401 }, { 1535, bk5ff }, { 2048, bk800 }, { 2049, bk801 }, { 2304, bk900 }, { 2559, bk9ff }, { 21760, bk5500 }, { 21778, bk5512 }, { 32768, bk8000 }, { 33280, bk8200 }, { 50288, bkc470 }, { 50292, bkc474 }, { 61440, bkf000 }, { 65535, bkffff } };
void breaks(void) {
  catch_all(); long odd = 0;
  for (u64 i = 0; i < sizeof all / sizeof *all; i++) {
    long h = attempt(all[i].f, 0); s("brk #"); num(all[i].n); came("", h, 0, 0); odd += !(h && hit.sig == SIGTRAP && hit.pc == (u64)all[i].f && hit.addr == hit.pc);
  }
  tell("other than a trap at the instruction", 1, odd);
}
