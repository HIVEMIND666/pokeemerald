// Linked after data_end.o, so a soft reset leaves these alone. See PcGameMain.
#include <setjmp.h>

unsigned char *gPcInitialData;
jmp_buf gPcResetPoint;
