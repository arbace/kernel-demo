#include "h.h"
unsigned _bcd2bin(u8); u8 _bin2bcd(unsigned);
int main(void) { for (int i = 0; i < 256; i++) { add(_bcd2bin(i)); add(_bin2bcd(i)); if (i < 100 && _bcd2bin(_bin2bcd(i)) != i) printf("%d does not come back\n", i); } said("bcd"); return 0; }
