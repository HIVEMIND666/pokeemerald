#ifndef GUARD_PC_GBA_FAULTS_H
#define GUARD_PC_GBA_FAULTS_H

#include <stdint.h>

struct FaultState
{
    uint32_t *regs[8]; // eax, ecx, edx, ebx, esp, ebp, esi, edi
    uint32_t *eip;
    uint32_t *eflags;
};

// Each returns 1 if the program can continue, or 0 if this is a real crash.
int FixNullAccess(struct FaultState *state, uint32_t address);
int FinishNullAccess(struct FaultState *state); // on the single-step trap after it
int FixDivide(struct FaultState *state);

#endif // GUARD_PC_GBA_FAULTS_H
