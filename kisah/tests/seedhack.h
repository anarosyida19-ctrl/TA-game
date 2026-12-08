/* Hanya untuk pengujian: paksa srand(time(NULL)) deterministik & matikan system("clear") pada kode ASLI. */
#include <time.h>
#include <stdlib.h>
#define system(x) 0
#define time(x) ((time_t)SEED)
