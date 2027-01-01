#include "h.h"
u16 crc16(u16, const u8 *, ul);
int main(void) { static u8 b[700]; for (int i = 0; i < 700; i++) b[i] = rnd(); printf("%x\n", crc16(0, (const u8 *)"123456789", 9)); for (int n = 0; n < 700; n += 7) add(crc16(n * 77, b + n % 9, n - n % 9)); said("sums"); return 0; }
