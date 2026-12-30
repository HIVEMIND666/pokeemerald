// Linked after data_end.o, so a soft reset and the pause menu leave these alone.
// See PcGameMain and PcSaveState.
#include <setjmp.h>

unsigned char *gPcInitialData;
unsigned char *gPcSavedState;
jmp_buf gPcResetPoint;
