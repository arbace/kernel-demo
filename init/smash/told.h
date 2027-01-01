/* told.h: the names of what look.S stored (our own writing). `0`; `kept`, the word the caller itself had put there; `left`, anything else, so a value of the function's. */
static const char *const smash_reg[8] = { "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11" };
static const char *smash_told(const unsigned long *w, int k) { return !w[k] ? "0" : w[k] == 0x5ec2e70000000000UL + 2 * (k + 1) ? "kept" : "left"; }
