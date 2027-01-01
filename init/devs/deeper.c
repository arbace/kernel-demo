/* What drivers ask with no device at hand: frames, fences, shared memory, queues, sleep, pages and registers. Ours. */
#include "devs.h"
void deeper(void) { inside("frames"); inside("fences"); inside("shared"); inside("rings"); inside("sleepy"); inside("smalls"); } void walls(void) { inside("walls"); }
