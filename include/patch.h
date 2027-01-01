#ifndef PATCH_H
#define PATCH_H

#include "inline.h"
#include "misc/utils.h"

#include <cstdint>
#include <type_traits>

/**
 * Writes a `b` branch at a function/address that goes to a function/address.
 *
 * @param ptr The pointer to the function/address that the `b` branch will go to.
 * @param destination The function/address where the `b` branch will be placed.
 */
void writeBranch(void *ptr, void *destination);

/**
 * Writes a `b` branch at an address that goes to a function.
 *
 * @tparam func The function that the `b` branch will go to.
 * @tparam dst The address where the `b` branch will be placed.
 *
 * @overload
 */
template<typename Func, typename Dest>
INLINE_FUNC void writeBranch(Func func, Dest dst)
{
    writeBranch(reinterpret_cast<void *>(func), reinterpret_cast<void *>(dst));
}

/**
 * Writes a `bl` branch at a function/address that goes to a function/address.
 *
 * @param ptr The pointer to the function/address that the `bl` branch will go to.
 * @param destination The function/address where the `bl` branch will be placed.
 */
void writeBranchBL(void *ptr, void *destination);

/**
 * Writes a `bl` branch at an address that goes to a function.
 *
 * @tparam func The function that the `bl` branch will go to.
 * @tparam dst The address where the `bl` branch will be placed.
 *
 * @overload
 */
template<typename Func, typename Dest>
INLINE_FUNC void writeBranchBL(Func func, Dest dst)
{
    writeBranchBL(reinterpret_cast<void *>(func), reinterpret_cast<void *>(dst));
}

/**
 * Writes a `b` branch at a function/address that goes to a function, and then branches back with a `b` branch at the end of the
 * function to just after the original function/address.
 *
 * @param ptr The pointer for where the first `b` branch will be placed.
 * @param funcStart The function that the first `b` branch will go to.
 * @param funcEnd The end of the function that branches back via a `b` branch to just after the original function/address.
 *
 * @warning `funcEnd` must be at the end of the starting function specified by `funcStart`.
 */
void writeStandardBranches(void *ptr, void *funcStart, void *funcEnd);

/**
 * Writes a `b` branch at an address that goes to a function, and then branches back with a `b` branch at the end of the
 * function to just after the address.
 *
 * @tparam ptr The pointer for where the first `b` branch will be placed.
 * @tparam funcStart The function that the first `b` branch will go to.
 * @tparam funcEnd The end of the function that branches back via a `b` branch to just after the address.
 *
 * @warning `funcEnd` must be at the end of the starting function specified by `funcStart`.
 *
 * @overload
 */
template<typename Ptr, typename FuncStart, typename FuncEnd>
INLINE_FUNC void writeStandardBranches(Ptr ptr, FuncStart funcStart, FuncEnd funcEnd)
{
    writeStandardBranches(reinterpret_cast<void *>(ptr),
                          reinterpret_cast<void *>(funcStart),
                          reinterpret_cast<void *>(funcEnd));
}

/**
 * Writes a `b` branch at the start of a function that goes to a different function.
 *
 * @param function The function that the `b` branch will go to.
 * @param destination The function where the `b` branch will be placed, in which the first instruction will be overwritten.
 *
 * @returns A pointer to the dynamic memory that contains the backed-up original instruction and the `b` branch that goes to
 * just after the start of the original function.
 *
 * @note This function effectively allows one function to be overwritten with another.
 *
 * @note The first instruction of the original function will be stored in dynamic memory, and a `b` branch that goes to just
 * after the start of the original function will be placed in dynamic memory directly after the backed-up first instruction.
 *
 * @note The returned pointer is intended to be used as a function pointer, which allows for calling the original function.
 */
void *hookFunction(void *function, void *destination);

/**
 * Writes a `b` branch at the start of a function that goes to a different function.
 *
 * @tparam function The function that the `b` branch will go to.
 * @tparam destination The function where the `b` branch will be placed, in which the first instruction will be overwritten.
 *
 * @returns A pointer to the dynamic memory that contains the backed-up original instruction and the `b` branch that goes to
 * just after the start of the original function.
 *
 * @note This function effectively allows one function to be overwritten with another.
 *
 * @note The first instruction of the original function will be stored in dynamic memory, and a `b` branch that goes to just
 * after the start of the original function will be placed in dynamic memory directly after the backed-up first instruction.
 *
 * @note The returned pointer is intended to be used as a function pointer, which allows for calling the original function.
 *
 * @overload
 */
template<typename Func, typename Dest>
INLINE_FUNC Func hookFunction(Func function, Dest destination)
{
    // `Func` and `Dest` must perfectly match in order for the hooked function to work properly
    static_assert(std::is_same_v<Func, Dest>);

    return reinterpret_cast<Func>(hookFunction(reinterpret_cast<void *>(function), reinterpret_cast<void *>(destination)));
}

/**
 * Writes a `b` branch at the start of a function that goes to a different function.
 *
 * @param function The function that the `b` branch will go to.
 * @param destination The function where the `b` branch will be placed, in which the first instruction will be overwritten.
 *
 * @returns A pointer to the dynamic memory that contains the backed-up original instruction and the `b` branch that goes to
 * just after the start of the original function.
 *
 * @note This function effectively allows one function to be overwritten with another.
 *
 * @note The first instruction of the original function will be stored in dynamic memory, and a `b` branch that goes to just
 * after the start of the original function will be placed in dynamic memory directly after the backed-up first instruction.
 *
 * @note The returned pointer is intended to be used as a function pointer, which allows for calling the original function.
 * @note The memory allocated for the instructions will be allocated from the `Arena Lo`.
 */
void *hookFunctionArena(void *function, void *destination);

/**
 * Writes a `b` branch at the start of a function that goes to a different function.
 *
 * @tparam function The function that the `b` branch will go to.
 * @tparam destination The function where the `b` branch will be placed, in which the first instruction will be overwritten.
 *
 * @returns A pointer to the dynamic memory that contains the backed-up original instruction and the `b` branch that goes to
 * just after the start of the original function.
 *
 * @note This function effectively allows one function to be overwritten with another.
 *
 * @note The first instruction of the original function will be stored in dynamic memory, and a `b` branch that goes to just
 * after the start of the original function will be placed in dynamic memory directly after the backed-up first instruction.
 *
 * @note The returned pointer is intended to be used as a function pointer, which allows for calling the original function.
 * @note The memory allocated for the instructions will be allocated from the `Arena Lo`.
 *
 * @overload
 */
template<typename Func, typename Dest>
INLINE_FUNC Func hookFunctionArena(Func function, Dest destination)
{
    // `Func` and `Dest` must perfectly match in order for the hooked function to work properly
    static_assert(std::is_same_v<Func, Dest>);

    return reinterpret_cast<Func>(hookFunctionArena(reinterpret_cast<void *>(function), reinterpret_cast<void *>(destination)));
}

/**
 * Undos the work done via `hookFunction`: Restores the first instruction from the dynamic memory, and then frees the dynamic
 * memory.
 *
 * @param trampoline The pointer to the dynamic memory that contains the backed-up original instruction and the `b` branch that
 * goes to just after the start of the original function.
 *
 * @returns `nullptr`.
 */
void *unhookFunction(void *trampoline);

/**
 * Undos the work done via `hookFunction`: Restores the first instruction from the dynamic memory, and then frees the dynamic
 * memory.
 *
 * @tparam trampoline The pointer to the dynamic memory that contains the backed-up original instruction and the `b` branch that
 * goes to just after the start of the original function.
 *
 * @returns `nullptr`.
 *
 * @overload
 */
template<typename Func>
INLINE_FUNC Func unhookFunction(Func trampoline)
{
    return reinterpret_cast<Func>(unhookFunction(reinterpret_cast<void *>(trampoline)));
}

/**
 * Undos the work done via `hookFunctionArena`: Restores the first instruction from the dynamic memory.
 *
 * @param trampoline The pointer to the dynamic memory that contains the backed-up original instruction and the `b` branch that
 * goes to just after the start of the original function.
 *
 * @returns `nullptr`.
 *
 *  @note This function does not free the dynamic memory used by the trampoline, as it was allocated from the arena, which does
 * not support freeing memory.
 */
void *unhookFunctionArena(void *trampoline);

/**
 * Undos the work done via `hookFunctionArena`: Restores the first instruction from the dynamic memory.
 *
 * @tparam trampoline The pointer to the dynamic memory that contains the backed-up original instruction and the `b` branch that
 * goes to just after the start of the original function.
 *
 * @returns `nullptr`.
 *
 *  @note This function does not free the dynamic memory used by the trampoline, as it was allocated from the arena, which does
 * not support freeing memory.
 *
 * @overload
 */
template<typename Func>
INLINE_FUNC Func unhookFunctionArena(Func trampoline)
{
    return reinterpret_cast<Func>(unhookFunctionArena(reinterpret_cast<void *>(trampoline)));
}

/**
 * Writes a `uint32_t` value to an address, and then clears the data cache and instruction cache for the address.
 *
 * @param address The address where the value will be written.
 * @param value The value to write.
 */
void applyAssemblyPatch(void *address, uint32_t value);

/**
 * Writes a `uint32_t` value to an address, and then clears the data cache and instruction cache for the address.
 *
 * @tparam address The address where the value will be written.
 * @param value The value to write.
 *
 * @overload
 */
template<typename Ptr>
INLINE_FUNC void applyAssemblyPatch(Ptr address, uint32_t value)
{
    applyAssemblyPatch(reinterpret_cast<void *>(address), value);
}

#endif
