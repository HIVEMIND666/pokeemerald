// Makes memory and division errors behave as they do on a GBA.
//
// The original game has a number of harmless bugs that read through a NULL
// pointer or divide by zero. A GBA has no memory protection: address 0 is
// readable (it holds the BIOS), writes there are ignored, and dividing by zero
// returns 0. A PC stops the program instead. The backends pass such faults
// here, and this patches up the CPU state so that the game carries on.
//
// For a NULL access, the pointer register is moved to a block of zeros, the CPU
// runs just that one instruction, and then the register is put back.

#include "gba_faults.h"
#include <string.h>

#define REGION 0x10000 // the low 64 KB is never mapped on Windows or Linux
#define TRAP_FLAG 0x100

static uint8_t sZeros[REGION * 3];

static struct
{
    int active;
    int reg;
    int isString;
    uint32_t original;
    uint32_t replacement;
} sStep;

struct Decoded
{
    int opcode;   // 0x100 is added for two-byte opcodes
    int regField;
    int base;     // register numbers, or -1
    int index;
    int scale;
    int length;
};

// Decodes prefixes, opcode and memory operand. The length leaves out immediates.
static void Decode(const uint8_t *code, struct Decoded *d)
{
    const uint8_t *p = code;
    int modrm, mod, rm;

    while (*p == 0x66 || *p == 0xF2 || *p == 0xF3 || *p == 0x2E || *p == 0x3E || *p == 0x64 || *p == 0x65 || *p == 0x26 || *p == 0x36)
        p++;
    d->opcode = *p++;
    if (d->opcode == 0x0F)
    {
        d->opcode = 0x100 + *p++;
        if (d->opcode == 0x138 || d->opcode == 0x13A)
            p++;
    }

    modrm = *p++;
    mod = modrm >> 6;
    rm = modrm & 7;
    d->regField = (modrm >> 3) & 7;
    d->base = rm;
    d->index = -1;
    d->scale = 0;
    if (mod != 3)
    {
        if (rm == 4)
        {
            int sib = *p++;

            d->scale = sib >> 6;
            d->index = (sib >> 3) & 7;
            if (d->index == 4)
                d->index = -1;
            d->base = sib & 7;
        }
        if (d->base == 5 && mod == 0)
        {
            d->base = -1;
            p += 4;
        }
        if (mod == 1)
            p += 1;
        else if (mod == 2)
            p += 4;
    }
    d->length = p - code;
}

int FixNullAccess(struct FaultState *state, uint32_t address)
{
    uint32_t zeros = ((uint32_t)sZeros + REGION - 1) & ~(REGION - 1);
    struct Decoded d;
    int reg;

    if (address >= REGION || sStep.active)
        return 0;

    // Calling a NULL function pointer: return to the caller at once.
    if (*state->eip < REGION)
    {
        uint32_t *stack = (uint32_t *)*state->regs[4];

        *state->eip = *stack;
        *state->regs[4] += 4;
        *state->regs[0] = 0;
        return 1;
    }

    Decode((const uint8_t *)*state->eip, &d);

    sStep.isString = 0;
    if (d.opcode >= 0xA4 && d.opcode <= 0xAF && d.opcode != 0xA8 && d.opcode != 0xA9)
    {
        // String instructions use esi and edi and advance them.
        sStep.isString = 1;
        reg = (*state->regs[6] == address) ? 6 : 7;
        if (*state->regs[reg] != address)
            return 0;
        sStep.replacement = zeros + address;
    }
    else if (d.base >= 0 && d.base != 4 && d.base != d.index)
    {
        reg = d.base;
        sStep.replacement = *state->regs[reg] + zeros;
    }
    else if (d.base < 0 && d.index >= 0)
    {
        reg = d.index;
        sStep.replacement = *state->regs[reg] + (zeros >> d.scale);
    }
    else
    {
        return 0;
    }

    sStep.active = 1;
    sStep.reg = reg;
    sStep.original = *state->regs[reg];
    *state->regs[reg] = sStep.replacement;
    *state->eflags |= TRAP_FLAG;
    return 1;
}

int FinishNullAccess(struct FaultState *state)
{
    uint32_t *reg;

    if (!sStep.active)
        return 0;

    // If the instruction loaded into the pointer register itself, keep the
    // loaded value.
    reg = state->regs[sStep.reg];
    if (sStep.isString)
        *reg = *reg - sStep.replacement + sStep.original;
    else if (*reg == sStep.replacement)
        *reg = sStep.original;

    sStep.active = 0;
    *state->eflags &= ~TRAP_FLAG;
    memset(sZeros, 0, sizeof(sZeros)); // drop anything that was written
    return 1;
}

int FixDivide(struct FaultState *state)
{
    struct Decoded d;

    Decode((const uint8_t *)*state->eip, &d);
    if ((d.opcode != 0xF6 && d.opcode != 0xF7) || d.regField < 6)
        return 0;

    if (d.opcode == 0xF6)
    {
        *state->regs[0] &= 0xFFFF0000;
    }
    else
    {
        // -2147483648 / -1 also faults. Its result is -2147483648 on ARM.
        if (!(*state->regs[0] == 0x80000000 && *state->regs[2] == 0xFFFFFFFF))
            *state->regs[0] = 0;
        *state->regs[2] = 0;
    }
    *state->eip += d.length;
    return 1;
}
