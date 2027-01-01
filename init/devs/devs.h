/* What the parts for devices, processors and ciphers share, beside the net program's library. Ours. */
#include "../net/net.h"
#include <asm/ioctl.h>
enum { N_clock_adjtime = 305 };
long inside(const char *test);                                 /* one test of the module (init/devs/inner), its report told */
void tree(const char *top, int deep, const char *const *not_); /* each file under TOP that can be read, by name; NOT_: pieces of paths left out */
void look(const char *p);                                      /* one file, whole */
long node(const char *sysdir, int block);                      /* opens a device by the number in SYSDIR/dev */
void ios(const char *w, long f, u32 cmd, void *p, int n);       /* an ioctl and N bytes of what came back */
extern const char *const none_[];
