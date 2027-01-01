#include "patch.h"
#include "cxx.h"
#include "misc/utils.h"

#include <cstdint>

static void writeBranchMain(void *ptr, void *destination, uint32_t branch)
{
    uint32_t delta = reinterpret_cast<uint32_t>(destination) - reinterpret_cast<uint32_t>(ptr);

    branch |= (delta & 0x03FFFFFC);

    uint32_t *p = reinterpret_cast<uint32_t *>(ptr);
    *p = branch;

    clear_DC_IC_Cache(ptr, sizeof(uint32_t));
}

void writeBranch(void *ptr, void *destination)
{
    uint32_t branch = 0x48000000; // b
    writeBranchMain(ptr, destination, branch);
}

void writeBranchBL(void *ptr, void *destination)
{
    uint32_t branch = 0x48000001; // bl
    writeBranchMain(ptr, destination, branch);
}

void writeStandardBranches(void *ptr, void *funcStart, void *funcEnd)
{
    // Write the main branch
    writeBranch(ptr, funcStart);

    // Write the returning branch
    writeBranch(funcEnd, reinterpret_cast<void *>(reinterpret_cast<uint32_t>(ptr) + 0x4));
}

void *hookFunction(void *function, void *destination)
{
    uint32_t *instructions = reinterpret_cast<uint32_t *>(function);
    uint32_t *trampoline = new (true) uint32_t[2];

    // Original instruction
    trampoline[0] = instructions[0];
    clear_DC_IC_Cache(&trampoline[0], sizeof(uint32_t));

    // Branch to original function past hook
    writeBranch(&trampoline[1], &instructions[1]);

    // Write actual hook
    writeBranch(&instructions[0], destination);

    return trampoline;
}

void *hookFunctionArena(void *function, void *destination)
{
    uint32_t *instructions = reinterpret_cast<uint32_t *>(function);
    uint32_t *trampoline = new (true, true) uint32_t[2];

    // Original instruction
    trampoline[0] = instructions[0];
    clear_DC_IC_Cache(&trampoline[0], sizeof(uint32_t));

    // Branch to original function past hook
    writeBranch(&trampoline[1], &instructions[1]);

    // Write actual hook
    writeBranch(&instructions[0], destination);

    return trampoline;
}

void *unhookFunctionMain(void *trampoline, bool arenaHook)
{
    if (!trampoline)
    {
        return nullptr;
    }

    uint32_t *instructions = reinterpret_cast<uint32_t *>(trampoline);

    // Restore the original instruction
    int32_t branchLength = instructions[1] & 0x03FFFFFC;

    // Check if this is a negative branch
    if (branchLength > 0x01FFFFFC)
    {
        const int32_t width = 26;
        const int32_t mask = (1 << (width - 1));
        branchLength = (branchLength ^ mask) - mask;
    }

    uint32_t instructionAddress = reinterpret_cast<uint32_t>(&instructions[0]);
    uint32_t *address = reinterpret_cast<uint32_t *>(instructionAddress + branchLength);
    *address = instructions[0];

    // Clear the cache for both the address and where the instructions were stored
    clear_DC_IC_Cache(address, sizeof(uint32_t));

    if (!arenaHook)
    {
        clear_DC_IC_Cache(instructions, sizeof(uint32_t) * 2);

        // Free the memory used by the trampoline
        delete[] instructions;
    }

    return nullptr;
}

void *unhookFunction(void *trampoline)
{
    return unhookFunctionMain(trampoline, false);
}

void *unhookFunctionArena(void *trampoline)
{
    return unhookFunctionMain(trampoline, true);
}

void applyAssemblyPatch(void *address, uint32_t value)
{
    *reinterpret_cast<uint32_t *>(address) = value;
    clear_DC_IC_Cache(address, sizeof(uint32_t));
}
